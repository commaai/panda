#ifndef BOARD_FLASH_LAYOUT_H
#define BOARD_FLASH_LAYOUT_H

#include <stdint.h>

// sectors 1 to 7, the app with its signature at the end. Its first word is the length without the signature
#define APP_FLASH_SIZE 0xE0000U
// linker symbol, see stm32h7x5_flash.ld
extern uint32_t app_start[APP_FLASH_SIZE / 4U];

#endif  // BOARD_FLASH_LAYOUT_H
