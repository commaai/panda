#ifndef BOARD_BOOTSTUB_DECLARATIONS_H
#define BOARD_BOOTSTUB_DECLARATIONS_H

#include "board/utils.h"

// ******************** Prototypes ********************
// no debug output. macros, so the strings aren't in the binary either
#define print(a) UNUSED(a)
#define puth(i) UNUSED(i)
// cppcheck-suppress misra-c2025-dir-4.9 ; like print() and puth(), a call that does nothing would be dead code
#define hexdump(a, l) UNUSED(a)

// ********************* Globals **********************
static uint8_t hw_type = 0;

#endif  // BOARD_BOOTSTUB_DECLARATIONS_H
