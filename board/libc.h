#ifndef BOARD_LIBC_H
#define BOARD_LIBC_H

// memcpy and memset are in board/stm32h7/libc.s
#include <string.h>

// a count of 1000 takes about 100us. The linker script puts it in one 32-byte flash line, across two the loop is 2.6x slower
static void delay(uint32_t a) {
  uint32_t n = a * 13U / 5U;
  volatile uint32_t i = 0U;
  while (i < n) {
    i++;
  }
}

#endif  // BOARD_LIBC_H
