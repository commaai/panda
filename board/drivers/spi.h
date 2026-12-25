#ifndef BOARD_DRIVERS_SPI_H
#define BOARD_DRIVERS_SPI_H

#include "board/drivers/drivers.h"

// H7 DMA2 located in D2 domain, so we need to use SRAM1/SRAM2
SECTION(".sram12") static uint8_t spi_buf_rx[SPI_BUF_SIZE] = {0};
SECTION(".sram12") static uint8_t spi_buf_tx[SPI_BUF_SIZE] = {0};
SECTION(".sram12") static uint8_t spi_buf_ready[1] = {0};

// SPI protocol, see python/spi.py for the host side.
//
// The host sends each request in one transfer, until the first byte it gets back is SPI_SLAVE_READY:
//   MOSI: endpoint, id (u32), tx_len (u16), rx_len (u16), data[tx_len], crc32 (u32)
// then reads rx_len bytes at a time, until the first byte is a response:
//   MISO: SPI_ACK or SPI_NACK, id (u32), len (u16), data[len], crc32 (u32)
// Multi-byte fields are little endian.
// The id is random for each new request, and stays the same when the host sends it again.
// The response always fits in rx_len, so the next transfer reads all of it.
// If a read gets SPI_SLAVE_READY instead, the host sends the request again.
// Anything that isn't a valid request is dropped, and we're ready for the next one.
// NACK means a valid request that we refused, e.g. CAN TX buffers are full.
//
// We queue what's next on every CS rising edge, whatever state the bus is in. If a transfer
// doesn't cleanly see what we queued, the host ends up sending its request again, and a
// repeat of the request we last handled (same id) gets the same response again instead
// of running twice. So it never matters how long we take to get to it.
#define SPI_SLAVE_READY 0x3CU
#define SPI_ACK 0xC3U
#define SPI_NACK 0x5AU
#define SPI_IDLE 0x00U  // sent on underrun

typedef struct {
  uint8_t endpoint;
  uint32_t id;
  uint16_t tx_len;
  uint16_t rx_len;
} spi_req_header_t;

#define SPI_REQ_HEADER_SIZE 9U
#define SPI_RESP_HEADER_SIZE 7U
#define SPI_CRC_SIZE 4U
#define SPI_CONTROL_REQUEST_SIZE 7U  // endpoint 0 data: request, param1, param2, length
#define SPI_RESP_OVERHEAD (SPI_RESP_HEADER_SIZE + SPI_CRC_SIZE)

#define SPI_ENDPOINT_INFO 0xF0U

static uint16_t spi_error_count = 0;

// low level SPI prototypes
static void llspi_init(void);
static void llspi_queue(const uint8_t *tx, uint16_t tx_len);
static uint16_t llspi_rx_count(void);

#ifndef BOOTSTUB
static bool spi_can_tx_ready = false;
#endif

// Handle one endpoint. Returns whether to ACK, and writes the response data length
static bool spi_handle_endpoint(uint8_t endpoint, const uint8_t *data, uint16_t data_len, uint16_t max_resp_len,
                                uint8_t *resp, uint16_t *resp_len) {
  bool ack = false;
  *resp_len = 0U;

  if (endpoint == 0U) {
    // request, then param1, param2 and length little endian
    if (data_len >= SPI_CONTROL_REQUEST_SIZE) {
      ControlPacket_t ctrl = {
        .request = data[0],
        .param1 = read_u16_le(&data[1]),
        .param2 = read_u16_le(&data[3]),
        .length = read_u16_le(&data[5]),
      };
      *resp_len = (uint16_t)comms_control_handler(&ctrl, resp);
      ack = true;
    }
  } else if ((endpoint == 1U) || (endpoint == 0x81U)) {
    *resp_len = (uint16_t)comms_can_read(resp, max_resp_len);
    ack = true;
  } else if (endpoint == 2U) {
#ifdef BOOTSTUB
    comms_endpoint2_write(data, data_len);
#endif
    ack = true;
#ifndef BOOTSTUB
  } else if (endpoint == 3U) {
    // NACK while the CAN TX buffers are full, the host retries
    if (spi_can_tx_ready) {
      spi_can_tx_ready = false;
      comms_can_write(data, data_len);
      ack = true;
    }
#endif
  } else if (endpoint == SPI_ENDPOINT_INFO) {
    // serial, HW type, bootstub
    (void)memcpy(resp, ((uint8_t *)UID_BASE), 12);
    resp[12] = hw_type;
    resp[13] = USB_PID & 0xFFU;
    *resp_len = 14U;
    ack = true;
  } else if (endpoint == 0xABU) {
    // test endpoint: mimics panda -> device transfer
    *resp_len = max_resp_len;
    ack = true;
  } else {
    // 0xAC is a test endpoint that always NACKs. the bootstub has no CAN and NACKs endpoint 3 too
  }

  return ack;
}

// Handle a request and build the response in spi_buf_tx. Returns the response size the host
// will read, or 0 if it's not a valid request
static uint16_t spi_process_request(uint16_t n) {
  static bool handled = false;
  static uint32_t handled_id = 0U;
  static uint32_t handled_crc = 0U;

  // n can include filler from the host's reads if we were slow, it's ignored
  spi_req_header_t req = {
    .endpoint = spi_buf_rx[0],
    .tx_len = read_u16_le(&spi_buf_rx[5]),
    .rx_len = read_u16_le(&spi_buf_rx[7]),
  };
  BYTE_ARRAY_TO_WORD(req.id, &spi_buf_rx[1]);
  uint16_t ret = 0U;
  uint32_t crc_pos = SPI_REQ_HEADER_SIZE + (uint32_t)req.tx_len;
  if ((crc_pos <= (SPI_BUF_SIZE - SPI_CRC_SIZE)) && ((crc_pos + SPI_CRC_SIZE) <= n)) {
    uint32_t crc;
    BYTE_ARRAY_TO_WORD(crc, &spi_buf_rx[crc_pos]);
    if ((crc32(spi_buf_rx, crc_pos) == crc) && (req.rx_len >= SPI_RESP_OVERHEAD) && (req.rx_len <= SPI_BUF_SIZE)) {
      if (!(handled && (req.id == handled_id) && (crc == handled_crc))) {
        // a new request. a repeat of the last one (same id) gets the same response again
        uint16_t max_data_len = req.rx_len - SPI_RESP_OVERHEAD;
        uint16_t data_len = 0U;
        bool ack = spi_handle_endpoint(req.endpoint, &spi_buf_rx[SPI_REQ_HEADER_SIZE], req.tx_len, max_data_len,
                                       &spi_buf_tx[SPI_RESP_HEADER_SIZE], &data_len);
        // like USB, a response is cut off at what the host reads
        data_len = ack ? (uint16_t)min_u32(data_len, max_data_len) : 0U;
        spi_buf_tx[0] = ack ? SPI_ACK : SPI_NACK;
        WORD_TO_BYTE_ARRAY(&spi_buf_tx[1], req.id);
        spi_buf_tx[5] = (uint8_t)(data_len & 0xFFU);
        spi_buf_tx[6] = (uint8_t)(data_len >> 8U);
        uint32_t len = SPI_RESP_HEADER_SIZE + min_u32(data_len, SPI_BUF_SIZE - SPI_RESP_OVERHEAD);
        uint32_t resp_crc = crc32(spi_buf_tx, len);
        WORD_TO_BYTE_ARRAY(&spi_buf_tx[len], resp_crc);
        handled = true;
        handled_id = req.id;
        handled_crc = crc;
      }
      ret = req.rx_len;
    } else {
      // looked like a request, but the CRC is wrong
      spi_error_count += 1U;
    }
  } else {
    // host's filler or a partial request, its length doesn't fit
  }
  return ret;
}

// Called at the end of every transfer: CS is active low, so it rises when the host is done
static void spi_cs_rising(void) {
  // what we queued for the transfer that just ended
  static bool response_queued = false;
  static uint16_t resp_len = 0U;

  // *** handle the transfer ***
  bool send_response = response_queued;
  uint16_t n = llspi_rx_count();
  if (n > 0U) {
    if (response_queued) {
      // the host read the response, so we're ready for the next request
      send_response = false;
    } else {
      // the host sent a request, we respond if it's valid
      resp_len = spi_process_request(n);
      send_response = resp_len > 0U;
    }
  }

  // *** setup next transfer with master ***
  if (send_response) {
    // send response to the master
    llspi_queue(spi_buf_tx, resp_len);
    response_queued = true;
  } else {
    // read from the master
    llspi_queue(spi_buf_ready, 1U);
    response_queued = false;
  }
}

static inline void spi_init(void) {
  crc32_init();
  llspi_init();

  // kick off the first read
  spi_buf_ready[0] = SPI_SLAVE_READY;
  llspi_queue(spi_buf_ready, 1U);
}

#ifndef BOOTSTUB
static void can_tx_comms_resume_spi(void) {
  spi_can_tx_ready = true;
}
#endif

#endif  // BOARD_DRIVERS_SPI_H
