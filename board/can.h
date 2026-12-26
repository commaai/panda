#ifndef BOARD_CAN_H
#define BOARD_CAN_H

#define PANDA_CAN_CNT 3U

#include "board/bytes.h"
#include "board/libc.h"
#include "opendbc/safety/can.h"

#define CANPACKET_HEAD_SIZE 6U
#define CANPACKET_SIZE_MAX (CANPACKET_HEAD_SIZE + CANPACKET_DATA_SIZE_MAX)

static uint32_t can_packed_len(uint8_t first_byte) {
  return CANPACKET_HEAD_SIZE + (uint32_t)dlc_to_len[first_byte >> 4U];
}

static void can_pack_header(const CANPacket_t *packet, uint8_t header[CANPACKET_HEAD_SIZE]) {
  uint32_t addr = ((uint32_t)packet->addr << 3U) | ((uint32_t)packet->extended << 2U) | ((uint32_t)packet->returned << 1U) | (uint32_t)packet->rejected;
  header[0] = (uint8_t)(((uint32_t)packet->data_len_code << 4U) | ((uint32_t)packet->bus << 1U) | (uint32_t)packet->fd);
  write_u32(header, CANPACKET_HEAD_SIZE, 1U, addr);
  header[5] = packet->checksum;
}

// to the byte layout of USB and SPI, see board/can_comms.h. Returns the length
static uint32_t can_pack(const CANPacket_t *packet, uint8_t bytes[CANPACKET_SIZE_MAX]) {
  can_pack_header(packet, bytes);
  uint32_t len = GET_LEN(packet);
  for (uint32_t i = 0U; i < len; i++) {
    bytes[CANPACKET_HEAD_SIZE + i] = packet->data[i];
  }
  return CANPACKET_HEAD_SIZE + len;
}

static void can_unpack(const uint8_t bytes[CANPACKET_SIZE_MAX], CANPacket_t *packet) {
  uint32_t addr = read_u32(bytes, CANPACKET_HEAD_SIZE, 1U);
  packet->fd = bytes[0] & 0x1U;
  packet->bus = (bytes[0] >> 1U) & 0x7U;
  packet->data_len_code = bytes[0] >> 4U;
  packet->rejected = (uint8_t)(addr & 0x1U);
  packet->returned = (uint8_t)((addr >> 1U) & 0x1U);
  packet->extended = (uint8_t)((addr >> 2U) & 0x1U);
  packet->addr = addr >> 3U;
  packet->checksum = bytes[5];
  uint32_t len = GET_LEN(packet);
  for (uint32_t i = 0U; i < len; i++) {
    packet->data[i] = bytes[CANPACKET_HEAD_SIZE + i];
  }
}

static void can_copy_data(CANPacket_t *to, const CANPacket_t *from) {
  uint32_t len = GET_LEN(from);
  if (len > 0U) {
    (void)memcpy(to->data, from->data, len);
  }
}

#endif  // BOARD_CAN_H
