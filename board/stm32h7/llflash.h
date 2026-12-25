#ifndef BOARD_STM32H7_LLFLASH_H
#define BOARD_STM32H7_LLFLASH_H

static bool flash_is_locked(void) {
  return (FLASH->CR1 & FLASH_CR_LOCK) != 0U;
}

static void flash_unlock(void) {
  FLASH->KEYR1 = 0x45670123U;
  FLASH->KEYR1 = 0xCDEF89ABU;
}

static bool flash_erase_sector(uint8_t sector, bool erase_unlocked) {
  bool ret = false;
  // don't erase the bootloader(sector 0)
  if ((sector != 0U) && (sector < 8U) && erase_unlocked) {
    FLASH->CR1 = ((uint32_t)sector << 8) | FLASH_CR_SER;
    FLASH->CR1 |= FLASH_CR_START;
    while ((FLASH->SR1 & FLASH_SR_QW) != 0U) {}
    ret = true;
  }
  return ret;
}

// volatile, the write has to stay between setting PG and waiting for it
static void flash_write_word(volatile uint32_t *addr, uint32_t data) {
  FLASH->CR1 |= FLASH_CR_PG;
  *addr = data;
  while ((FLASH->SR1 & FLASH_SR_QW) != 0U) {}
}

static void flush_write_buffer(void) {
  if ((FLASH->SR1 & FLASH_SR_WBNE) != 0U) {
    FLASH->CR1 |= FLASH_CR_FW;
    while ((FLASH->SR1 & FLASH_SR_QW) != 0U) {}
  }
}

#endif  // BOARD_STM32H7_LLFLASH_H
