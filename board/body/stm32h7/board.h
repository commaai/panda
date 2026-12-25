#ifndef BOARD_BODY_STM32H7_BOARD_H
#define BOARD_BODY_STM32H7_BOARD_H

#include "board/config.h"
#include "board/body/body.h"
#include "board/body/boards/board_declarations.h"
#include "board/body/boards/board_body.h"

static void detect_board_type(void) {
  // there's one body, current_board always points to it
  hw_type = HW_TYPE_BODY;
}

#endif  // BOARD_BODY_STM32H7_BOARD_H
