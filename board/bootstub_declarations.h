#ifndef BOARD_BOOTSTUB_DECLARATIONS_H
#define BOARD_BOOTSTUB_DECLARATIONS_H

#include "board/sys/sys.h"
#include "board/utils.h"

// ********************* Globals **********************
static uint8_t hw_type = 0;

// ******************** faults ********************
// no debug output, health packet or safety mode here: a debugger can read what happened
static void fault_occurred(uint32_t fault) {
  static volatile uint32_t faults = 0U;
  faults |= fault;
}

static void fault_occurred_value(uint32_t fault, uint32_t value) {
  UNUSED(value);
  fault_occurred(fault);
}

#endif  // BOARD_BOOTSTUB_DECLARATIONS_H
