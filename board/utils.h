#ifndef BOARD_UTILS_H
#define BOARD_UTILS_H

#include <stddef.h>

// places an object in a linker section, for buffers that must live in a RAM region other than the DTCM.
// These sections are NOLOAD and the startup code doesn't clear them: an initializer there has to be zero, which is what
// ram_test_startup leaves in all of the RAM. The bootstubs have no RAM test: there these buffers start with what was in
// RAM, whatever their initializer says, and must be written before they are read
// cppcheck-suppress-macro misra-c2025-dir-1.2 ; ISO C has no way to choose the section of an object
#define SECTION(name) __attribute__((section(name)))

// code runs from flash without an instruction cache, and flash is read in 32-byte lines: a small loop that
// crosses a line boundary fetches two lines on every iteration, so hot loops start on a line instead
// cppcheck-suppress-macro misra-c2025-dir-1.2 ; ISO C has no way to align a function
#define FLASH_LINE_ALIGNED __attribute__((aligned(32)))

// An address as a number, read from the bytes of the pointer (little endian). Only where the number is the purpose: the hash
// of a register's address and addresses in the log. GCC makes no code for it
static inline uint32_t address_of(const volatile void *object) {
  const volatile void *p = object;
  const uint8_t *b = (const uint8_t *)&p;
  return (uint32_t)b[0] | ((uint32_t)b[1] << 8U) | ((uint32_t)b[2] << 16U) | ((uint32_t)b[3] << 24U);
}

static inline uint32_t min_u32(uint32_t a, uint32_t b) {
  return (a < b) ? a : b;
}

static inline uint8_t clamp_u8(uint8_t x, uint8_t low, uint8_t high) {
  return (x > high) ? high : ((x < low) ? low : x);
}

static inline float clamp_f32(float x, float low, float high) {
  return (x > high) ? high : ((x < low) ? low : x);
}

static inline int32_t abs_i32(int32_t a) {
  // cppcheck-suppress misra-c2025-1.3 ; the callers' values come from 16 bits, far from INT32_MIN
  return (a > 0) ? a : -a;
}

// STM32 HAL defines this
#ifndef UNUSED
#define UNUSED(x) ((void)(x))
#endif

// compute the time elapsed (in microseconds) from 2 counter samples
// case where ts < ts_last is ok: overflow is properly re-casted into uint32_t
static uint32_t get_ts_elapsed(uint32_t ts, uint32_t ts_last) {
  return ts - ts_last;
}

#endif  // BOARD_UTILS_H
