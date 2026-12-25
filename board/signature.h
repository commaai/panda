#ifndef BOARD_SIGNATURE_H
#define BOARD_SIGNATURE_H

// linker symbol, see stm32h7x5_flash.ld
extern int app_start[0xc000]; // Only first 3 sectors of size 0x4000 are used

#define SIGNATURE_CHUNK_LEN 64U

// the signature follows the firmware, whose length is the first word. offset is that of the chunk in the signature
static uint32_t get_signature_chunk(uint8_t *resp, uint32_t offset) {
  uint32_t ret = 0U;
  uint32_t pos = (uint32_t)app_start[0];
  if (pos <= (sizeof(app_start) - (2U * SIGNATURE_CHUNK_LEN))) {
    (void)memcpy(resp, &((const uint8_t *)app_start)[pos + offset], SIGNATURE_CHUNK_LEN);
    ret = SIGNATURE_CHUNK_LEN;
  }
  return ret;
}

#endif  // BOARD_SIGNATURE_H
