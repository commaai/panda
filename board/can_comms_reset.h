#ifndef BOARD_CAN_COMMS_RESET_H
#define BOARD_CAN_COMMS_RESET_H

#include "board/can_comms.h"

// drops the partial packets, for the control request that only the panda has
static void comms_can_reset(void) {
  can_partial.write.ptr = 0U;
  can_partial.write.size = 0U;
  can_partial.read.ptr = 0U;
  can_partial.read.size = 0U;
}

#endif  // BOARD_CAN_COMMS_RESET_H
