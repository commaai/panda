#ifndef BOARD_BYTES_H
#define BOARD_BYTES_H

#include <stdint.h>

// everything on USB, SPI and in the app image is little endian, whatever its alignment

static uint16_t read_u16(const uint8_t src[2]) {
  return (uint16_t)((uint32_t)src[0] | ((uint32_t)src[1] << 8U));
}

static uint32_t read_u32(const uint8_t src[4]) {
  return (uint32_t)src[0] | ((uint32_t)src[1] << 8U) | ((uint32_t)src[2] << 16U) | ((uint32_t)src[3] << 24U);
}

static void write_u16(uint8_t dst[2], uint16_t val) {
  dst[0] = (uint8_t)(val & 0xFFU);
  dst[1] = (uint8_t)(val >> 8U);
}

static void write_u32(uint8_t dst[4], uint32_t val) {
  dst[0] = (uint8_t)(val & 0xFFU);
  dst[1] = (uint8_t)((val >> 8U) & 0xFFU);
  dst[2] = (uint8_t)((val >> 16U) & 0xFFU);
  dst[3] = (uint8_t)(val >> 24U);
}

#endif  // BOARD_BYTES_H
