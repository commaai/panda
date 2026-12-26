#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include <stdbool.h>

#define USBPACKET_MAX_SIZE 0x40U

// USB definitions
#define USB_VID 0x3801U

#ifdef BOOTSTUB
  #define USB_PID 0xDDEEU
#else
  #define USB_PID 0xDDCCU
#endif

// platform includes
#ifdef STM32H7
  #include "board/stm32h7/stm32h7_config.h"
#else
  // building for tests
  #include "board/fake_stm.h"
#endif

#endif  // BOARD_CONFIG_H
