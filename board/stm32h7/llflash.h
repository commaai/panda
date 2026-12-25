#ifndef BOARD_STM32H7_LLFLASH_H
#define BOARD_STM32H7_LLFLASH_H

static bool flash_is_locked(void) {
  return (FLASH->CR1 & FLASH_CR_LOCK) != 0U;
}

static void flash_unlock(void) {
  FLASH->KEYR1 = 0x45670123U;
  FLASH->KEYR1 = 0xCDEF89ABU;
}

static void flash_wait(void) {
  while ((FLASH->SR1 & FLASH_SR_QW) != 0U) {}
}

static bool flash_erase_sector(uint32_t sector) {
  bool ret = false;
  // don't erase the bootloader(sector 0)
  if ((sector > 0U) && (sector < 8U)) {
    FLASH->CR1 = (sector << 8U) | FLASH_CR_SER;
    FLASH->CR1 |= FLASH_CR_START;
    flash_wait();
    ret = true;
  }
  return ret;
}

static void flash_write_word(volatile uint32_t *addr, uint32_t data) {
  FLASH->CR1 |= FLASH_CR_PG;
  *addr = data;
  flash_wait();
}

static void flush_write_buffer(void) {
  if ((FLASH->SR1 & FLASH_SR_WBNE) != 0U) {
    FLASH->CR1 |= FLASH_CR_FW;
    flash_wait();
  }
}

#endif  // BOARD_STM32H7_LLFLASH_H
