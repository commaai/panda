#ifndef BOARD_CAN_COMMS_H
#define BOARD_CAN_COMMS_H

/*
  CAN transactions to and from the host come in the form of
  a certain number of CANPacket_t. The transaction is split
  into multiple transfers or chunks.

  CAN packet byte layout (wire format used by comms_can_{read,write}):
  +--------+--------+--------+--------+--------+--------+--------+------------------------------+
  | byte 0 | byte 1 | byte 2 | byte 3 | byte 4 | byte 5 | byte 6 | ... byte 13 / byte 69        |
  +--------+--------+--------+--------+--------+--------+--------+------------------------------+
  | DLC    | addr   | addr   | addr   | flags  | cksum  | data0  | ... data7 / data63           |
  | bus    |        |        |        |        |        |        | (classic CAN / CAN FD)       |
  | fd     |        |        |        |        |        |        |                              |
  +--------+--------+--------+--------+--------+--------+--------+------------------------------+
  Byte/bit fields:
    byte 0: DLC[7:4], bus[3:1], fd[0]
    bytes 1..4: (addr << 3) | (extended << 2) | (returned << 1) | rejected
    byte 5: checksum = XOR(header[0..4] + payload)
    bytes 6..13 (classic CAN, up to 8 bytes) / bytes 6..69 (CAN FD, up to 64 bytes): payload

  USB/SPI transfer chunking used by this file:
  +--------------------------------------------+   ...   +--------------------------------------------+
  | transport chunk 0                          |         | transport chunk N                          |
  +--------------------------------------------+         +--------------------------------------------+
  | concatenated CANPacket_t bytes             |         | continuation and/or next CANPacket_t bytes |
  | (no per-64-byte counter/header in protocol)|         |                                            |
  +--------------------------------------------+         +--------------------------------------------+

  * comms_can_read outputs this buffer in chunks of a specified length.
    chunks are always the given length, except the last one.
  * comms_can_write reads in this buffer in chunks.
  * both functions maintain an overflow buffer for a partial CANPacket_t that
    spans multiple transfers/chunks.
  * the overflow buffers are reset by a dedicated control transfer handler,
    which is sent by the host on each start of a connection.
*/

#define MAX_CAN_MSGS_PER_USB_BULK_TRANSFER 51U
#define MAX_CAN_MSGS_PER_SPI_BULK_TRANSFER 170U

typedef struct {
  uint32_t ptr;   // bytes of the packet that were transferred
  uint32_t size;  // length of the packet, equal to ptr once it's complete
  uint8_t data[CANPACKET_SIZE_MAX];
} asm_buffer;

static asm_buffer can_read_buffer = {.ptr = 0U, .size = 0U};

static int32_t comms_can_read(uint8_t *data, uint32_t max_len) {
  uint32_t pos = 0U;
  bool available = true;
  CANPacket_t can_packet = {0};

  while ((pos < max_len) && available) {
    if (can_read_buffer.ptr == can_read_buffer.size) {
      available = can_pop(&can_rx_q, &can_packet);
      if (available) {
        can_read_buffer.size = can_pack(&can_packet, can_read_buffer.data);
        can_read_buffer.ptr = 0U;
      }
    }

    uint32_t ptr = can_read_buffer.ptr;
    uint32_t size = can_read_buffer.size;
    while ((ptr < size) && (pos < max_len)) {
      data[pos] = can_read_buffer.data[ptr];
      ptr++;
      pos++;
    }
    can_read_buffer.ptr = ptr;
  }

  return (int32_t)pos;
}

static asm_buffer can_write_buffer = {.ptr = 0U, .size = 0U};

// send on CAN
static void comms_can_write(const uint8_t *data, uint32_t len) {
  uint32_t pos = 0U;

  while (pos < len) {
    if (can_write_buffer.ptr == can_write_buffer.size) {
      // the first byte of a packet has its length
      can_write_buffer.size = can_packed_len(data[pos]);
      can_write_buffer.ptr = 0U;
    }

    uint32_t ptr = can_write_buffer.ptr;
    uint32_t size = can_write_buffer.size;
    while ((ptr < size) && (pos < len)) {
      can_write_buffer.data[ptr] = data[pos];
      ptr++;
      pos++;
    }
    can_write_buffer.ptr = ptr;

    if (ptr == size) {
      CANPacket_t to_push = {0};
      can_unpack(can_write_buffer.data, &to_push);
      can_send(&to_push, to_push.bus, false);
    }
  }

  refresh_can_tx_slots_available();
}

static void comms_can_reset(void) {
  can_write_buffer.ptr = 0U;
  can_write_buffer.size = 0U;
  can_read_buffer.ptr = 0U;
  can_read_buffer.size = 0U;
}

// TODO: make this more general!
static void refresh_can_tx_slots_available(void) {
  if (can_tx_check_min_slots_free(MAX_CAN_MSGS_PER_USB_BULK_TRANSFER)) {
    can_tx_comms_resume_usb();
  }
  if (can_tx_check_min_slots_free(MAX_CAN_MSGS_PER_SPI_BULK_TRANSFER)) {
    can_tx_comms_resume_spi();
  }
}

#endif  // BOARD_CAN_COMMS_H
