#ifndef BOARD_BOOTSTUB_DECLARATIONS_H
#define BOARD_BOOTSTUB_DECLARATIONS_H

#include "board/utils.h"

// ******************** Prototypes ********************
// no debug output. inline, so the strings aren't in the binary either
static inline void print(const char *a) {
  UNUSED(a);
}

static inline void puth(uint32_t i) {
  UNUSED(i);
}

// ********************* Globals **********************
static uint8_t hw_type = 0;

#endif  // BOARD_BOOTSTUB_DECLARATIONS_H
