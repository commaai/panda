#ifndef BOARD_DRIVERS_SELF_TEST_H
#define BOARD_DRIVERS_SELF_TEST_H

#include "board/crc.h"

// UM2331 CPU_SM_0, RAM_SM_0/7/8, FLASH_SM_0/7/9
// at boot: all of RAM in board/stm32h7/self_test.s before the C runtime, then CPU, FPU and the whole flash image
// at 8Hz: CPU, FPU, one RAM block, an ECC scrub of the DMA RAMs and one flash chunk, ECC flags of every RAM in use
// UM2331 DMA_SM_3/4 at 8Hz: one DMA copy across the D1 to D2 interconnect, transfer errors of the sound DMAs, SPI's in llspi_queue

// keep in sync with board/stm32h7/self_test.s
#define SELF_TEST_PASS 0x5AFEC0DEU

// all IRQs share one priority, so each tick slice stays short
#define RAM_TEST_BLOCK_WORDS 64U
// consecutive blocks overlap by two words, for coupling across a block boundary
#define RAM_TEST_STEP (RAM_TEST_BLOCK_WORDS - 2U)
// bytes kept clear of the frames of the running test
#define RAM_TEST_STACK_WINDOW 512U
// one alias per address bit above the block, AXI SRAM needs the most, 0x100 to 0x40000
#define RAM_TEST_ALIASES 11U
// SRAM1/2 and SRAM4 words read per tick for ECC scrubbing
#define RAM_SCRUB_WORDS 64U
#define FLASH_CRC_CHUNK 0x400U
// a longer app isn't tested but a fault, so a damaged length is found in the next tick
#define FLASH_CRC_MAX_LEN 0x30000U

// linker symbols, see stm32h7x5_flash.ld
// all of a RAM, whatever objects are in it
#define DTCMRAM_WORDS (0x20000U / 4U)
#define AXISRAM_WORDS (0x50000U / 4U)
#define ITCMRAM_WORDS (0x10000U / 4U)
#define SRAM12_WORDS (0x8000U / 4U)
#define SRAM4_WORDS (0x4000U / 4U)
extern volatile uint32_t dtcmram[DTCMRAM_WORDS];
extern volatile uint32_t axisram[AXISRAM_WORDS];
extern volatile uint32_t itcmram[ITCMRAM_WORDS];
extern const volatile uint32_t sram12[SRAM12_WORDS];
extern const volatile uint32_t sram4[SRAM4_WORDS];
extern uint32_t self_test_cookie;

// RM0468 Table 11, every RAM in use, not the ETM and backup RAMs
static RAMECC_MonitorTypeDef *const ecc_monitors[] = {
  RAMECC1_Monitor1, RAMECC1_Monitor2, RAMECC1_Monitor3, RAMECC1_Monitor4, RAMECC1_Monitor6,
  RAMECC2_Monitor1, RAMECC2_Monitor2, RAMECC2_Monitor3, RAMECC3_Monitor1,
};
#define ECC_MONITOR_CNT (sizeof(ecc_monitors) / sizeof(ecc_monitors[0]))

#ifdef ALLOW_DEBUG
#define SELF_TEST_CPU 0U
#define SELF_TEST_RAM 1U
#define SELF_TEST_FLASH 2U
#define SELF_TEST_RAM_ECC 3U
#define SELF_TEST_FLASH_ECC 4U
#define SELF_TEST_DMA 5U
static uint8_t self_test_fail = 0U;
static uint32_t flash_crc_flip = 0U;

// the flash CRC injection goes through the CRC compare
static void self_test_inject(uint8_t test) {
  if (test == SELF_TEST_FLASH) {
    flash_crc_flip = 1U;
  } else if (test <= SELF_TEST_DMA) {
    self_test_fail |= (uint8_t)(1U << test);
  } else {
    // not a self test, nothing to inject
  }
}

static bool self_test_injected(uint8_t test) {
  bool ret = (self_test_fail & (uint8_t)(1U << test)) != 0U;
  self_test_fail &= (uint8_t)~(1U << test);
  return ret;
}
#endif

// board/stm32h7/self_test.s, which calls nothing
uint32_t cpu_test(void);
uint32_t fpu_test(void);

static bool cpu_fpu_ok(void) {
  bool cpu_ok = cpu_test() == SELF_TEST_PASS;
  bool fpu_ok = fpu_test() == SELF_TEST_PASS;
  return cpu_ok && fpu_ok;
}

// march c-, word wide
static bool ram_test_march(volatile uint32_t p[RAM_TEST_BLOCK_WORDS], uint32_t bg) {
  const uint32_t inv = ~bg;
  bool ok = true;
  for (uint32_t i = 0U; i < RAM_TEST_BLOCK_WORDS; i++) {
    p[i] = bg;
  }
  for (uint32_t i = 0U; i < RAM_TEST_BLOCK_WORDS; i++) {
    ok = (p[i] == bg) && ok;
    p[i] = inv;
  }
  for (uint32_t i = 0U; i < RAM_TEST_BLOCK_WORDS; i++) {
    ok = (p[i] == inv) && ok;
    p[i] = bg;
  }
  for (uint32_t i = RAM_TEST_BLOCK_WORDS; i > 0U; i--) {
    ok = (p[i - 1U] == bg) && ok;
    p[i - 1U] = inv;
  }
  for (uint32_t i = RAM_TEST_BLOCK_WORDS; i > 0U; i--) {
    ok = (p[i - 1U] == inv) && ok;
    p[i - 1U] = bg;
  }
  for (uint32_t i = 0U; i < RAM_TEST_BLOCK_WORDS; i++) {
    ok = (p[i] == bg) && ok;
  }
  return ok;
}

// the stack guard faults on access and the running frames can't hold test patterns, both are covered at boot
// words of the DTCM from the one at start on
static bool ram_test_skip(uint32_t start, uint32_t words) {
  uint32_t start_addr = D1_DTCMRAM_BASE + (start * 4U);
  uint32_t end_addr = start_addr + (words * 4U);
  uint32_t sp = __get_MSP();
  uint32_t guard = address_of(stack_guard);
  bool guard_hit = (start_addr < (guard + STACK_GUARD_SIZE)) && (end_addr > guard);
  bool stack_hit = (start_addr < (sp + RAM_TEST_STACK_WINDOW)) && (end_addr > (sp - RAM_TEST_STACK_WINDOW));
  return guard_hit || stack_hit;
}

// a decoder fault on an address bit above the block makes the block share cells with an alias, which then reads the patterns
typedef struct {
  uint32_t word;  // not in the RAM if there's none to check
  uint32_t val;
} ram_alias;

static bool ram_test_aliases_ok(const volatile uint32_t *ram, uint32_t size, const ram_alias alias[RAM_TEST_ALIASES]) {
  bool ok = true;
  for (uint8_t i = 0U; i < RAM_TEST_ALIASES; i++) {
    uint32_t word = alias[i].word;
    if (word < size) {
      ok = (ram[word] == alias[i].val) && ok;
    }
  }
  return ok;
}

// transparent, interrupts stay off while the block holds test patterns. block is the one from the word at start of ram
// the march covers the address decoder within the block, the aliases the address bits above it (UM2331 RAM_SM_8),
// checked after both backgrounds since an alias can hold one of them already
static bool ram_test_block(volatile uint32_t block[RAM_TEST_BLOCK_WORDS], uint32_t start, const volatile uint32_t *ram, uint32_t size) {
  // in SRAM1/2 by the linker script, outside the tested regions, copies are read back instead
  static volatile uint32_t ram_test_backup[RAM_TEST_BLOCK_WORDS];
  ram_alias alias[RAM_TEST_ALIASES] = {0};
  uint32_t bit = RAM_TEST_BLOCK_WORDS;
  for (uint8_t i = 0U; i < RAM_TEST_ALIASES; i++) {
    uint32_t word = start ^ bit;
    alias[i].word = ((ram == dtcmram) && ram_test_skip(word, 1U)) ? UINT32_MAX : word;
    bit <<= 1U;
  }
  bool ok = true;
  ENTER_CRITICAL()
  // the block can hold the MPU protected safety state
  mpu_safety_open();
  // and any other object, so all are written before the test and read again after it
  __DMB();
  for (uint32_t i = 0U; i < RAM_TEST_BLOCK_WORDS; i++) {
    ram_test_backup[i] = block[i];
  }
  for (uint32_t i = 0U; i < RAM_TEST_BLOCK_WORDS; i++) {
    uint32_t backup = ram_test_backup[i];
    ok = (block[i] == backup) && ok;
  }
  for (uint8_t i = 0U; i < RAM_TEST_ALIASES; i++) {
    uint32_t word = alias[i].word;
    if (word < size) {
      alias[i].val = ram[word];
    }
  }
  ok = ram_test_march(block, 0x00000000U) && ok;
  ok = ram_test_aliases_ok(ram, size, alias) && ok;
  ok = ram_test_march(block, 0x55555555U) && ok;
  ok = ram_test_aliases_ok(ram, size, alias) && ok;
  for (uint32_t i = 0U; i < RAM_TEST_BLOCK_WORDS; i++) {
    block[i] = ram_test_backup[i];
  }
  for (uint32_t i = 0U; i < RAM_TEST_BLOCK_WORDS; i++) {
    uint32_t backup = ram_test_backup[i];
    ok = (block[i] == backup) && ok;
  }
  __DMB();
  mpu_safety_close();
  EXIT_CRITICAL()
  return ok;
}

// next block of the running pass, wraps around all regions, failed is set to the block address on a failure
static bool ram_test_next(uint32_t *failed) {
  // SRAM1/2 and SRAM4 hold the DMA buffers, which DMA can write mid test, and the test's own backup, they're covered at boot, by ECC and the scrub
  static uint8_t region = 0U;
  static uint32_t next = 0U;
  uint32_t start;
  uint32_t size;
  bool ok;
  // the last block ends at the end of the RAM
  if (region == 0U) {
    size = DTCMRAM_WORDS;
    start = min_u32(next, DTCMRAM_WORDS - RAM_TEST_BLOCK_WORDS);
    ok = true;
    if (!ram_test_skip(start, RAM_TEST_BLOCK_WORDS)) {
      ok = ram_test_block(&dtcmram[start], start, dtcmram, DTCMRAM_WORDS);
    }
    *failed = D1_DTCMRAM_BASE + (start * 4U);
  } else if (region == 1U) {
    size = AXISRAM_WORDS;
    start = min_u32(next, AXISRAM_WORDS - RAM_TEST_BLOCK_WORDS);
    ok = ram_test_block(&axisram[start], start, axisram, AXISRAM_WORDS);
    *failed = D1_AXISRAM_BASE + (start * 4U);
  } else {
    size = ITCMRAM_WORDS;
    start = min_u32(next, ITCMRAM_WORDS - RAM_TEST_BLOCK_WORDS);
    ok = ram_test_block(&itcmram[start], start, itcmram, ITCMRAM_WORDS);
    *failed = start * 4U;  // it starts at address 0
  }
  next += RAM_TEST_STEP;
  if (next >= size) {
    region = (uint8_t)((region + 1U) % 3U);
    next = 0U;
  }
  return ok;
}

// UM2331 RAM_SM_7, a read reveals an ECC error in RAM that isn't march tested at runtime
static void ram_scrub_next(void) {
  static uint32_t word = 0U;
  for (uint32_t i = 0U; i < RAM_SCRUB_WORDS; i++) {
    if (word < SRAM12_WORDS) {
      (void)sram12[word];
    } else {
      (void)sram4[word - SRAM12_WORDS];
    }
    word = (word + 1U) % (SRAM12_WORDS + SRAM4_WORDS);
  }
}

// board/crypto/sign.py: length, image, crc32 of everything before it, version tag and version, signature
static uint32_t flash_crc_len(void) {
  uint32_t len = app_start[0];
  return ((len >= 12U) && (len < FLASH_CRC_MAX_LEN)) ? (len - 12U) : 0U;
}

static uint32_t flash_crc_stored(void) {
  return read_u32((const uint8_t *)app_start, FLASH_CRC_MAX_LEN, flash_crc_len());
}

// crc is set to the computed CRC once a pass completes
static bool flash_test_next(uint32_t *crc_out) {
  static uint32_t offset = 0U;
  static uint32_t crc = 0xFFFFFFFFU;
  bool ok = true;
  uint32_t len = flash_crc_len();
  // the length is in the flash under test, so it can change during a pass
  if (offset < len) {
    uint32_t n = min_u32(FLASH_CRC_CHUNK, len - offset);
    crc = crc32_update(crc, (const uint8_t *)app_start, FLASH_CRC_MAX_LEN, offset, offset + n);
    offset += n;
  }
  if (offset >= len) {
#ifdef ALLOW_DEBUG
    crc ^= flash_crc_flip;
    flash_crc_flip = 0U;
#endif
    *crc_out = crc ^ 0xFFFFFFFFU;
    ok = (len != 0U) && (*crc_out == flash_crc_stored());
    offset = 0U;
    crc = 0xFFFFFFFFU;
  }
  return ok;
}

#define DMA_TEST_WORDS 8U
static const uint32_t dma_test_pattern[DMA_TEST_WORDS] = {
  0x5AA5F00FU, 0xA55A0FF0U, 0x12345678U, 0x9ABCDEF0U, 0x0F1E2D3CU, 0x4B5A6978U, 0x87968574U, 0xC3D2E1F0U,
};
// in SRAM1, by the linker script
static uint32_t dma_test_buf[DMA_TEST_WORDS] = {0};

static void dma_test_start(void) {
  uint32_t len = DMA_TEST_WORDS;
#ifdef ALLOW_DEBUG
  // a short copy leaves the last word cleared
  if (self_test_injected(SELF_TEST_DMA)) {
    len -= 1U;
  }
#endif
  for (uint8_t i = 0U; i < DMA_TEST_WORDS; i++) {
    dma_test_buf[i] = 0U;
  }
  DMA2->HIFCR = DMA_HIFCR_CTCIF7 | DMA_HIFCR_CHTIF7 | DMA_HIFCR_CTEIF7 | DMA_HIFCR_CDMEIF7 | DMA_HIFCR_CFEIF7;
  DMA2_Stream7->NDTR = len;
  // the cleared buffer lands in SRAM1 before the DMA starts
  __DMB();
  DMA2_Stream7->CR |= DMA_SxCR_EN;
}

// flash to SRAM1, memory to memory needs the FIFO
static void dma_test_init(void) {
  register_set_address(&(DMA2_Stream7->PAR), dma_test_pattern);
  register_set_buffer(&(DMA2_Stream7->M0AR), dma_test_buf);
  register_set(&(DMA2_Stream7->FCR), DMA_SxFCR_DMDIS | DMA_SxFCR_FTH, DMA_SxFCR_DMDIS | DMA_SxFCR_FTH);
  register_set(&(DMA2_Stream7->CR), DMA_SxCR_DIR_1 | DMA_SxCR_PINC | DMA_SxCR_MINC | DMA_SxCR_PSIZE_1 | DMA_SxCR_MSIZE_1, 0x01FFFFFEU);
  dma_test_start();
}

// 0 if it passed, else bits 0-7 the wrong words, 8-11 DMA1 stream 0/1 and BDMA channel 0/1 errors, 22-27 the DMA2 stream 7 flags with TCIF7 if not done
static uint32_t dma_test_next(void) {
  uint32_t err = (DMA2->HISR & (DMA_HISR_TCIF7 | DMA_HISR_TEIF7 | DMA_HISR_DMEIF7 | DMA_HISR_FEIF7)) ^ DMA_HISR_TCIF7;
  for (uint8_t i = 0U; i < DMA_TEST_WORDS; i++) {
    err |= (dma_test_buf[i] != dma_test_pattern[i]) ? (1UL << i) : 0U;
  }
  // mic on DMA1 stream 0, sound and siren on DMA1 stream 1, SAI4 on BDMA channels 0 and 1, a sound stop clears them in between
  err |= ((DMA1->LISR & DMA_LISR_TEIF0) != 0U) ? (1UL << 8) : 0U;
  err |= ((DMA1->LISR & DMA_LISR_TEIF1) != 0U) ? (1UL << 9) : 0U;
  err |= ((BDMA->ISR & BDMA_ISR_TEIF0) != 0U) ? (1UL << 10) : 0U;
  err |= ((BDMA->ISR & BDMA_ISR_TEIF1) != 0U) ? (1UL << 11) : 0U;
  dma_test_start();
  return err;
}

// ram_addr is the failing block, 0 at boot, flash_crc the computed CRC
static void self_test_check(bool cpu_ok, bool ram_ok, uint32_t ram_addr, bool flash_ok, uint32_t flash_crc) {
  bool cpu_pass = cpu_ok;
  bool ram_pass = ram_ok;
  bool flash_pass = flash_ok;
#ifdef ALLOW_DEBUG
  if (self_test_injected(SELF_TEST_CPU)) {
    cpu_pass = false;
  }
  if (self_test_injected(SELF_TEST_RAM)) {
    ram_pass = false;
  }
#endif
  if (!cpu_pass) {
    fault_occurred(FAULT_SELF_TEST_CPU);
  }
  if (!ram_pass) {
    fault_occurred_value(FAULT_SELF_TEST_RAM, ram_addr);
  }
  if (!flash_pass) {
    fault_occurred_value(FAULT_SELF_TEST_FLASH, flash_crc);
  }
  uint32_t flash_sr = FLASH->SR1;
  uint32_t ecc_sr = 0U;
  // the monitor index in the top 4 bits and the failing word within that RAM
  uint32_t ecc_far = 0U;
  for (uint8_t i = 0U; i < ECC_MONITOR_CNT; i++) {
    uint32_t sr = ecc_monitors[i]->SR;
    if ((ecc_far == 0U) && ((sr & (RAMECC_SR_DEDF | RAMECC_SR_DEBWDF)) != 0U)) {
      ecc_far = ((uint32_t)i << 28U) | (ecc_monitors[i]->FAR & 0x0FFFFFFFU);
    }
    ecc_sr |= sr;
  }
#ifdef ALLOW_DEBUG
  if (self_test_injected(SELF_TEST_FLASH_ECC)) {
    flash_sr |= FLASH_SR_DBECCERR;
  }
  if (self_test_injected(SELF_TEST_RAM_ECC)) {
    ecc_sr |= RAMECC_SR_DEDF;
  }
#endif
  // a CPU read with a double ECC error bus faults, this catches the DMA reads from flash
  if ((flash_sr & FLASH_SR_DBECCERR) != 0U) {
    fault_occurred_value(FAULT_ECC, FLASH->ECC_FA1);
  }
  if ((ecc_sr & (RAMECC_SR_DEDF | RAMECC_SR_DEBWDF)) != 0U) {
    fault_occurred_value(FAULT_ECC, ecc_far);
  }
}

static void self_test_init(void) {
  crc32_init();

  // the boot RAM test wrote every word, so no RAM holds an unset ECC code anymore
  for (uint8_t i = 0U; i < ECC_MONITOR_CNT; i++) {
    ecc_monitors[i]->SR = 0U;
    register_set(&(ecc_monitors[i]->CR), RAMECC_CR_ECCELEN, 0x3CU);
  }

  bool ram_ok = (self_test_cookie == SELF_TEST_PASS);
  self_test_cookie = 0U;
  uint32_t len = flash_crc_len();
  uint32_t crc = crc32((const uint8_t *)app_start, FLASH_CRC_MAX_LEN, len);
  bool flash_ok = (len != 0U) && (crc == flash_crc_stored());
  self_test_check(cpu_fpu_ok(), ram_ok, 0U, flash_ok, crc);
  dma_test_init();
}

// called at 8Hz
static void self_test_tick(void) {
  bool cpu_ok = cpu_fpu_ok();
  uint32_t ram_addr = 0U;
  bool ram_ok = ram_test_next(&ram_addr);
  ram_scrub_next();
  uint32_t crc = 0U;
  bool flash_ok = flash_test_next(&crc);
  self_test_check(cpu_ok, ram_ok, ram_addr, flash_ok, crc);
  uint32_t dma_err = dma_test_next();
  if (dma_err != 0U) {
    fault_occurred_value(FAULT_DMA, dma_err);
  }
}

#endif  // BOARD_DRIVERS_SELF_TEST_H
