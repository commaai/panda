#ifndef BOARD_UTILS_H
#define BOARD_UTILS_H

#include <stddef.h>
#include <stdint.h>

#ifdef PANDA_APP
// An address as a number, read from the bytes of the pointer (little endian). Only where the number is the purpose: the hash
// of a register's address and addresses in the log. GCC makes no code for it
static inline uint32_t address_of(const volatile void *object) {
  const volatile void *p = object;
  const uint8_t *b = (const uint8_t *)&p;
  return (uint32_t)b[0] | ((uint32_t)b[1] << 8U) | ((uint32_t)b[2] << 16U) | ((uint32_t)b[3] << 24U);
}
#endif

static inline uint32_t min_u32(uint32_t a, uint32_t b) {
  return (a < b) ? a : b;
}

// for the body's motors
#if defined(PANDA_BODY) && !defined(BOOTSTUB)
static int32_t abs_i32(int32_t a) {
  int32_t ret = a;
  if (a < 0) {
    ret = (a > -INT32_MAX) ? -a : INT32_MAX;
  }
  return ret;
}
#endif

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
