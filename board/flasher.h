#ifndef BOARD_FLASHER_H
#define BOARD_FLASHER_H

#include "board/bytes.h"
#include "board/flash_layout.h"
#include "board/provision.h"

// of app_start, for the host
#define APP_START_ADDRESS 0x8020000U
#define APP_FLASH_WORDS (APP_FLASH_SIZE / 4U)

_Static_assert(sizeof(GITVERSION) <= USBPACKET_MAX_SIZE, "version must fit in one USB packet");

// flasher state variables
typedef struct {
  bool unlocked;
  uint32_t words;  // written since the unlock
} flasher_state_t;
static flasher_state_t flasher = {.unlocked = false, .words = 0U};

static int32_t comms_control_handler(const ControlPacket_t *req, uint8_t resp[CTRL_RESP_MAX]) {
  static const char version[] = GITVERSION;
  int32_t resp_len = 0xc;
  bool reset_requested = false;

  // flasher machine
  resp[0] = 0xffU;
  resp[1] = 0U;
  resp[2] = req->request;
  resp[3] = (uint8_t)~req->request;
  resp[4] = 0xdeU;
  resp[5] = 0xadU;
  resp[6] = 0xd0U;
  resp[7] = 0x0dU;
  write_u32(resp, CTRL_RESP_MAX, 8U, flasher.unlocked ? (APP_START_ADDRESS + (flasher.words * 4U)) : 0U);

  switch (req->request) {
    // **** 0xb0: flasher echo
    case 0xb0:
      resp[1] = 0xffU;
      break;
    // **** 0xb1: unlock flash
    case 0xb1:
      if (flash_is_locked()) {
        flash_unlock();
        resp[1] = 0xffU;
      }
      led_set(LED_GREEN, true);
      flasher.unlocked = true;
      flasher.words = 0U;
      break;
    // **** 0xb2: erase sector
    case 0xb2:
      if (flash_erase_sector((uint8_t)req->param1, flasher.unlocked)) {
        resp[1] = 0xffU;
      }
      break;
    // **** 0xc1: get hardware type
    case 0xc1:
      resp[0] = hw_type;
      resp_len = 1;
      break;
    // **** 0xc3: fetch MCU UID
    case 0xc3:
      (void)memcpy(resp, mcu_uid, sizeof(mcu_uid));
      resp_len = (int32_t)sizeof(mcu_uid);
      break;
    // **** 0xd0: fetch serial number
    case 0xd0:
      // addresses are OTP
      if (req->param1 == 1U) {
        (void)memcpy(resp, device_serial_number, sizeof(device_serial_number));
        resp_len = (int32_t)sizeof(device_serial_number);
      } else {
        get_provision_chunk(resp);
        resp_len = (int32_t)sizeof(provision_chunk);
      }
      break;
    // **** 0xd1: enter bootloader mode
    case 0xd1:
      // this allows reflashing of the bootstub
      switch (req->param1) {
        case 0U:
          enter_bootloader_mode = ENTER_BOOTLOADER_MAGIC;
          reset_requested = true;
          break;
        case 1U:
          enter_bootloader_mode = ENTER_SOFTLOADER_MAGIC;
          reset_requested = true;
          break;
        default:
          // no such mode
          break;
      }
      break;
    // **** 0xd6: get version
    case 0xd6:
      for (uint32_t i = 0U; i < sizeof(version); i++) {
        resp[i] = (uint8_t)version[i];
      }
      resp_len = (int32_t)sizeof(version) - 1;
      break;
    // **** 0xd8: reset ST
    case 0xd8:
      flush_write_buffer();
      reset_requested = true;
      break;
    default:
      // unknown request, only the echo above
      break;
  }

  if (reset_requested) {
    NVIC_SystemReset();
  }
  return resp_len;
}

static void comms_endpoint2_write(const uint8_t *data, uint32_t len) {
  led_set(LED_RED, false);
  for (uint32_t i = 0U; (i + 4U) <= len; i += 4U) {
    // nothing to write to before the unlock or past the end of the flash
    if (flasher.unlocked && (flasher.words < APP_FLASH_WORDS)) {
      flash_write_word(&app_start[flasher.words], read_u32(data, len, i));
      flasher.words += 1U;
    }
  }
  led_set(LED_RED, true);
}

static void usb_endpoint_write(uint32_t endpoint, const uint8_t *data, uint32_t len) {
  if (endpoint == 2U) {
    comms_endpoint2_write(data, len);
  }
}

// no CAN in the bootstub, so there's nothing to read
static void usb_endpoint1_read(void) {
  if (current_int0_alt_setting == 0U) {
    if ((USBx_INEP(1U)->DIEPINT & USB_OTG_DIEPMSK_ITTXFEMSK) != 0U) {
      USB_WritePacket(response, 0U, 1U);
    }
  }
}

static bool spi_endpoint_write(uint8_t endpoint, const uint8_t *data, uint32_t len) {
  usb_endpoint_write(endpoint, data, len);
  return endpoint == 2U;
}

static _Noreturn void soft_flasher_start(void) {
  enter_bootloader_mode = 0;

  flasher_peripherals_init();

  gpio_usb_init();
  led_init();

  // enable comms
  usb_init();
  if (current_board->has_spi) {
    gpio_spi_init();
    spi_init();
  }

  // green LED on for flashing
  led_set(LED_GREEN, true);

  enable_interrupts();

  for (;;) {
    // blink the green LED fast
    led_set(LED_GREEN, false);
    delay(500000);
    led_set(LED_GREEN, true);
    delay(500000);
  }
}

#endif  // BOARD_FLASHER_H
