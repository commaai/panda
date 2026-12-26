#ifndef BOARD_FLASH_LAYOUT_H
#define BOARD_FLASH_LAYOUT_H

// linker symbols, see stm32h7x5_flash.ld

// sectors 1 to 7, the app with its signature at the end. Its first word is the length without the signature
#define APP_FLASH_SIZE 0xE0000U
extern uint32_t app_start[APP_FLASH_SIZE / 4U];

#define MCU_UID_SIZE 12U
extern const uint8_t mcu_uid[MCU_UID_SIZE];

// OTP, written in manufacturing
#define DEVICE_SERIAL_NUMBER_SIZE 0x10U
extern const uint8_t device_serial_number[DEVICE_SERIAL_NUMBER_SIZE];
#define PROVISION_CHUNK_LEN 0x20U
extern const uint8_t provision_chunk[PROVISION_CHUNK_LEN];

#endif  // BOARD_FLASH_LAYOUT_H
