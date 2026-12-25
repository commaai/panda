#ifndef BOARD_BOOTSTUB_DECLARATIONS_H
#define BOARD_BOOTSTUB_DECLARATIONS_H

#include "board/utils.h"

// ******************** Prototypes ********************
// no debug output. macros, so the strings aren't in the binary either
#define print(a) UNUSED(a)
#define puth(i) UNUSED(i)
#define hexdump(a, l) UNUSED(a)

// ********************* Globals **********************
static uint8_t hw_type = 0;

#endif  // BOARD_BOOTSTUB_DECLARATIONS_H
