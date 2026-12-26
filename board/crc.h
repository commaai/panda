#ifndef BOARD_CRC_H
#define BOARD_CRC_H

#include "board/utils.h"

// standard CRC-32, same as zlib's crc32()
static uint32_t crc32_table[256] = {0};

static void crc32_init(void) {
  for (uint32_t i = 0U; i < 256U; i++) {
    uint32_t c = i;
    for (uint8_t j = 0U; j < 8U; j++) {
      c = ((c & 1U) != 0U) ? (0xEDB88320U ^ (c >> 1U)) : (c >> 1U);
    }
    crc32_table[i] = c;
  }
}

// of the bytes from start to before end, in an array of size bytes.
// Runs for every byte of every SPI transfer, the linker script puts its loop on a flash line
static uint32_t crc32_update(uint32_t crc, const uint8_t *dat, uint32_t size, uint32_t start, uint32_t end) {
  uint32_t ret = crc;
  uint32_t n = min_u32(end, size);
  for (uint32_t i = start; i < n; i++) {
    ret = crc32_table[(ret ^ dat[i]) & 0xFFU] ^ (ret >> 8U);
  }
  return ret;
}

// of the first len bytes
static uint32_t crc32(const uint8_t *dat, uint32_t size, uint32_t len) {
  return crc32_update(0xFFFFFFFFU, dat, size, 0U, len) ^ 0xFFFFFFFFU;
}

#endif  // BOARD_CRC_H
