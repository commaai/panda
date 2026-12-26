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

#ifndef BOOTSTUB
static void assert_fatal(bool condition, const char *msg) {
  if (!condition) {
    print("ASSERT FAILED\n");
    print(msg);
    while (true) {
      // hang
    }
  }
}
#endif

#endif  // BOARD_LIBC_H
