#ifndef BOARD_LIBC_H
#define BOARD_LIBC_H

// memcpy and memset are in board/stm32h7/libc.s
#include <string.h>

// busy loop, also in libc.s: a count of 1000 takes about 100us
void delay(uint32_t a);

#endif  // BOARD_LIBC_H
