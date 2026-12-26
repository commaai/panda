#ifndef BOARD_SIGNATURE_H
#define BOARD_SIGNATURE_H

#include "board/flash_layout.h"

#define SIGNATURE_CHUNK_LEN 64U

// the signature follows the firmware, whose length is the first word. offset is that of the chunk in the signature
static uint32_t get_signature_chunk(uint8_t *resp, uint32_t offset) {
  uint32_t ret = 0U;
  uint32_t pos = app_start[0];
  if (pos <= (APP_FLASH_SIZE - (2U * SIGNATURE_CHUNK_LEN))) {
    const uint8_t *app = (const uint8_t *)app_start;
    (void)memcpy(resp, &app[pos + offset], SIGNATURE_CHUNK_LEN);
    ret = SIGNATURE_CHUNK_LEN;
  }
  return ret;
}

#endif  // BOARD_SIGNATURE_H
