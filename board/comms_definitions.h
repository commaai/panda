#ifndef BOARD_COMMS_DEFINITIONS_H
#define BOARD_COMMS_DEFINITIONS_H

// a control request, over USB in its setup packet and over SPI as these fields without padding
typedef struct {
  uint8_t request;
  uint16_t param1;
  uint16_t param2;
  uint16_t length;
} ControlPacket_t;

// the response of a control request fits in one USB packet, SPI has space for more
#define CTRL_RESP_MAX 0x40U

// each firmware implements these
static int32_t comms_control_handler(const ControlPacket_t *req, uint8_t resp[CTRL_RESP_MAX]);
static void usb_endpoint_write(uint32_t endpoint, const uint8_t *data, uint32_t len);
static void usb_endpoint1_read(void);
static void usb_endpoint3_done(void);
static bool spi_endpoint_write(uint8_t endpoint, const uint8_t *data, uint32_t len);

#ifndef BOOTSTUB
static void comms_can_write(const uint8_t *data, uint32_t len);
static int32_t comms_can_read(uint8_t *data, uint32_t max_len);
static void refresh_can_tx_slots_available(void);
#endif

#endif  // BOARD_COMMS_DEFINITIONS_H
