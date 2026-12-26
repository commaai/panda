#ifndef BOARD_BYTES_H
#define BOARD_BYTES_H

#include <stdint.h>

// everything on USB, SPI and in the app image is little endian, whatever its alignment

static uint16_t read_u16(const uint8_t src[2]) {
  return (uint16_t)((uint32_t)src[0] | ((uint32_t)src[1] << 8U));
}

// the 4 bytes at pos of an array of size bytes. Past its end zero is read, and nothing is written
static uint32_t read_u32(const uint8_t *src, uint32_t size, uint32_t pos) {
  uint32_t ret = 0U;
  if ((size >= 4U) && (pos <= (size - 4U))) {
    ret = (uint32_t)src[pos] | ((uint32_t)src[pos + 1U] << 8U) | ((uint32_t)src[pos + 2U] << 16U) | ((uint32_t)src[pos + 3U] << 24U);
  }
  return ret;
}

// the body has neither health packets nor SPI
#ifndef PANDA_BODY
static void write_u16(uint8_t dst[2], uint16_t val) {
  dst[0] = (uint8_t)(val & 0xFFU);
  dst[1] = (uint8_t)(val >> 8U);
}
#endif

static void write_u32(uint8_t *dst, uint32_t size, uint32_t pos, uint32_t val) {
  if ((size >= 4U) && (pos <= (size - 4U))) {
    dst[pos] = (uint8_t)(val & 0xFFU);
    dst[pos + 1U] = (uint8_t)((val >> 8U) & 0xFFU);
    dst[pos + 2U] = (uint8_t)((val >> 16U) & 0xFFU);
    dst[pos + 3U] = (uint8_t)(val >> 24U);
  }
}

#endif  // BOARD_BYTES_H
