#ifndef BOARD_CAN_COMMS_H
#define BOARD_CAN_COMMS_H

/*
  CAN transactions to and from the host come in the form of
  a certain number of CANPacket_t. The transaction is split
  into multiple transfers or chunks.

  The byte layout of a packet is in board/can.h.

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

// the packets that the last transfers ended in
static struct {
  asm_buffer read;
  asm_buffer write;
} can_partial = {.read = {.ptr = 0U, .size = 0U}, .write = {.ptr = 0U, .size = 0U}};

static int32_t comms_can_read(uint8_t *data, uint32_t max_len) {
  uint32_t pos = 0U;
  bool available = true;
  CANPacket_t can_packet = {0};

  while ((pos < max_len) && available) {
    if (can_partial.read.ptr == can_partial.read.size) {
      available = can_pop(&can_rx_q, &can_packet);
      if (available) {
        can_partial.read.size = can_pack(&can_packet, can_partial.read.data);
        can_partial.read.ptr = 0U;
      }
    }

    uint32_t ptr = can_partial.read.ptr;
    uint32_t size = can_partial.read.size;
    while ((ptr < size) && (pos < max_len)) {
      data[pos] = can_partial.read.data[ptr];
      ptr++;
      pos++;
    }
    can_partial.read.ptr = ptr;
  }

  return (int32_t)pos;
}

// send on CAN
static void comms_can_write(const uint8_t *data, uint32_t len) {
  uint32_t pos = 0U;

  while (pos < len) {
    if (can_partial.write.ptr == can_partial.write.size) {
      // the first byte of a packet has its length
      can_partial.write.size = can_packed_len(data[pos]);
      can_partial.write.ptr = 0U;
    }

    uint32_t ptr = can_partial.write.ptr;
    uint32_t size = can_partial.write.size;
    while ((ptr < size) && (pos < len)) {
      can_partial.write.data[ptr] = data[pos];
      ptr++;
      pos++;
    }
    can_partial.write.ptr = ptr;

    if (ptr == size) {
      CANPacket_t to_push = {0};
      can_unpack(can_partial.write.data, &to_push);
      can_send(&to_push, to_push.bus, false);
    }
  }

  refresh_can_tx_slots_available();
}

// TODO: make this more general!
static void comms_can_reset(void) {
  can_partial.write.ptr = 0U;
  can_partial.write.size = 0U;
  can_partial.read.ptr = 0U;
  can_partial.read.size = 0U;
}

static void refresh_can_tx_slots_available(void) {
  if (can_tx_check_min_slots_free(MAX_CAN_MSGS_PER_USB_BULK_TRANSFER)) {
    can_tx_comms_resume_usb();
  }
  if (can_tx_check_min_slots_free(MAX_CAN_MSGS_PER_SPI_BULK_TRANSFER)) {
    can_tx_comms_resume_spi();
  }
}

#endif  // BOARD_CAN_COMMS_H
