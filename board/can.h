#ifndef BOARD_CAN_H
#define BOARD_CAN_H

#include "board/libc.h"
#include "opendbc/safety/can.h"

#define PANDA_CAN_CNT 3U

/*
  CAN packet byte layout, on USB and SPI and for the checksum. The host checks a hash of this file.
  +--------+--------+--------+--------+--------+--------+--------+------------------------------+
  | byte 0 | byte 1 | byte 2 | byte 3 | byte 4 | byte 5 | byte 6 | ... byte 13 / byte 69        |
  +--------+--------+--------+--------+--------+--------+--------+------------------------------+
  | DLC    | addr   | addr   | addr   | addr   | cksum  | data0  | ... data7 / data63           |
  | bus    | flags  |        |        |        |        |        | (classic CAN / CAN FD)       |
  | fd     |        |        |        |        |        |        |                              |
  +--------+--------+--------+--------+--------+--------+--------+------------------------------+
  Byte/bit fields:
    byte 0: DLC[7:4], bus[3:1], fd[0]
    bytes 1..4: (addr << 3) | (extended << 2) | (returned << 1) | rejected, little endian
    byte 5: checksum = XOR(header[0..4] + payload)
    bytes 6..13 (classic CAN, up to 8 bytes) / bytes 6..69 (CAN FD, up to 64 bytes): payload
*/
#define CANPACKET_HEAD_SIZE 6U
#define CANPACKET_SIZE_MAX (CANPACKET_HEAD_SIZE + CANPACKET_DATA_SIZE_MAX)

static uint32_t can_packed_len(uint8_t first_byte) {
  return CANPACKET_HEAD_SIZE + (uint32_t)dlc_to_len[first_byte >> 4U];
}

static void can_pack_header(const CANPacket_t *packet, uint8_t header[CANPACKET_HEAD_SIZE]) {
  uint32_t word = ((uint32_t)packet->addr << 3U) | ((uint32_t)packet->extended << 2U) | ((uint32_t)packet->returned << 1U) | (uint32_t)packet->rejected;
  header[0] = (uint8_t)(((uint32_t)packet->data_len_code << 4U) | ((uint32_t)packet->bus << 1U) | (uint32_t)packet->fd);
  header[1] = (uint8_t)(word & 0xFFU);
  header[2] = (uint8_t)((word >> 8U) & 0xFFU);
  header[3] = (uint8_t)((word >> 16U) & 0xFFU);
  header[4] = (uint8_t)((word >> 24U) & 0xFFU);
  header[5] = packet->checksum;
}

// returns the length
static uint32_t can_pack(const CANPacket_t *packet, uint8_t bytes[CANPACKET_SIZE_MAX]) {
  can_pack_header(packet, bytes);
  uint32_t len = GET_LEN(packet);
  for (uint32_t i = 0U; i < len; i++) {
    bytes[CANPACKET_HEAD_SIZE + i] = packet->data[i];
  }
  return CANPACKET_HEAD_SIZE + len;
}

static void can_unpack(const uint8_t bytes[CANPACKET_SIZE_MAX], CANPacket_t *packet) {
  uint32_t word = (uint32_t)bytes[1] | ((uint32_t)bytes[2] << 8U) | ((uint32_t)bytes[3] << 16U) | ((uint32_t)bytes[4] << 24U);
  packet->fd = bytes[0] & 0x1U;
  packet->bus = (bytes[0] >> 1U) & 0x7U;
  packet->data_len_code = bytes[0] >> 4U;
  packet->rejected = (uint8_t)(word & 0x1U);
  packet->returned = (uint8_t)((word >> 1U) & 0x1U);
  packet->extended = (uint8_t)((word >> 2U) & 0x1U);
  packet->addr = word >> 3U;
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
