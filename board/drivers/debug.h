#ifndef BOARD_DRIVERS_DEBUG_H
#define BOARD_DRIVERS_DEBUG_H

#include "board/drivers/drivers.h"

#define DEBUG_BUFFER_SIZE 0x400U

static char debug_buffer[DEBUG_BUFFER_SIZE] = {0};
// only accessed in critical sections
static uint16_t debug_write_ptr = 0;
static uint16_t debug_read_ptr = 0;

static bool debug_get_char(char *elem) {
  bool ret = false;

  ENTER_CRITICAL();
  if (debug_write_ptr != debug_read_ptr) {
    *elem = debug_buffer[debug_read_ptr];
    debug_read_ptr = (debug_read_ptr + 1U) % DEBUG_BUFFER_SIZE;
    ret = true;
  }
  EXIT_CRITICAL();

  return ret;
}

static void putch(const char a) {
  ENTER_CRITICAL();
  uint16_t next_write_ptr = (debug_write_ptr + 1U) % DEBUG_BUFFER_SIZE;
  if (next_write_ptr == debug_read_ptr) {
    // Drop the oldest byte when the buffer is full.
    debug_read_ptr = (debug_read_ptr + 1U) % DEBUG_BUFFER_SIZE;
  }
  debug_buffer[debug_write_ptr] = a;
  debug_write_ptr = next_write_ptr;
  EXIT_CRITICAL();
}

static void print(const char *a) {
  for (const char *in = a; *in != '\0'; in++) {
    if (*in == '\n') {
      putch('\r');
    }
    putch(*in);
  }
}

static void puthx(uint32_t i, uint8_t len) {
  const char c[] = "0123456789abcdef";
  for (uint32_t digits = min_u32(len, 8U); digits > 0U; digits--) {
    putch(c[(i >> ((digits - 1U) * 4U)) & 0xFU]);
  }
}

static void puth(uint32_t i) {
  puthx(i, 8U);
}

static void hexdump(const uint8_t *a, uint32_t len) {
  for (uint32_t i = 0U; i < len; i++) {
    if ((i != 0U) && ((i % 16U) == 0U)) {
      print("\n");
    }
    puthx(a[i], 2U);
    print(" ");
  }
  print("\n");
}

// decimal, without leading zeros
static void putd(uint32_t i) {
  const char c[] = "0123456789";
  for (uint32_t place = 1000000000U; place > 1U; place /= 10U) {
    if (i >= place) {
      putch(c[(i / place) % 10U]);
    }
  }
  putch(c[i % 10U]);
}

#endif  // BOARD_DRIVERS_DEBUG_H
