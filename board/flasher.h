#ifndef BOARD_FLASHER_H
#define BOARD_FLASHER_H

// from the linker script
#define APP_START_ADDRESS 0x8020000U
#define APP_FLASH_SIZE 0xE0000U  // sectors 1 to 7
// the app's length in bytes, its vector table, and the signature at its end
extern const uint8_t app_start[APP_FLASH_SIZE];

_Static_assert(sizeof(GITVERSION) <= USBPACKET_MAX_SIZE, "version must fit in one USB packet");

// where the next write goes, NULL until the flash is unlocked
static uint32_t *prog_ptr = NULL;

static uint32_t comms_control_handler(const ControlPacket_t *req, uint8_t *resp) {
  static const char version[] = GITVERSION;
  uint32_t resp_len = 12U;

  // flasher machine
  uint32_t prog_addr = (uint32_t)prog_ptr;
  resp[0] = 0xffU;
  resp[1] = 0U;
  resp[2] = req->request;
  resp[3] = (uint8_t)~req->request;
  resp[4] = 0xdeU;
  resp[5] = 0xadU;
  resp[6] = 0xd0U;
  resp[7] = 0x0dU;
  WORD_TO_BYTE_ARRAY(&resp[8], prog_addr);

  bool reset = false;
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
      prog_ptr = (uint32_t *)APP_START_ADDRESS;
      break;
    // **** 0xb2: erase sector
    case 0xb2:
      if (prog_ptr != NULL) {
        if (flash_erase_sector((uint8_t)req->param1)) {
          resp[1] = 0xffU;
        }
      }
      break;
    // **** 0xc1: get hardware type
    case 0xc1:
      resp[0] = hw_type;
      resp_len = 1;
      break;
    // **** 0xc3: fetch MCU UID
    case 0xc3:
      (void)memcpy(resp, ((uint8_t *)UID_BASE), 12);
      resp_len = 12;
      break;
    // **** 0xd0: fetch serial number
    case 0xd0:
      // addresses are OTP
      if (req->param1 == 1U) {
        (void)memcpy(resp, (uint8_t *)DEVICE_SERIAL_NUMBER_ADDRESS, 0x10);
        resp_len = 0x10;
      } else {
        get_provision_chunk(resp);
        resp_len = PROVISION_CHUNK_LEN;
      }
      break;
    // **** 0xd1: enter bootloader mode
    case 0xd1:
      // this allows reflashing of the bootstub
      if (req->param1 == 0U) {
        print("-> entering bootloader\n");
        enter_bootloader_mode = ENTER_BOOTLOADER_MAGIC;
        NVIC_SystemReset();
      } else if (req->param1 == 1U) {
        print("-> entering softloader\n");
        enter_bootloader_mode = ENTER_SOFTLOADER_MAGIC;
        NVIC_SystemReset();
      } else {
        // unknown mode
        print("Bootloader mode invalid\n");
      }
      break;
    // **** 0xd6: get version
    case 0xd6:
      (void)memcpy(resp, version, sizeof(version));
      resp_len = sizeof(version) - 1U;
      break;
    // **** 0xd8: reset ST
    case 0xd8:
      reset = true;
      break;
    default:
      // unknown request, only the header above
      break;
  }
  if (reset) {
    flush_write_buffer();
    NVIC_SystemReset();
  }
  return resp_len;
}

// cppcheck-suppress misra-c2012-8.13 ; the app's writes to data, and they share the prototype
uint32_t comms_can_read(uint8_t *data, uint32_t max_len) {
  UNUSED(data);
  UNUSED(max_len);
  return 0U;
}

static void comms_endpoint2_write(const uint8_t *data, uint32_t len) {
  led_set(LED_RED, false);
  for (uint32_t i = 0U; i < (len / 4U); i++) {
    // nothing to write to before the unlock or past the end of the flash
    if ((prog_ptr != NULL) && ((uint32_t)prog_ptr < (APP_START_ADDRESS + APP_FLASH_SIZE))) {
      uint32_t word;
      BYTE_ARRAY_TO_WORD(word, &data[i * 4U]);
      flash_write_word(prog_ptr, word);
      prog_ptr++;
    }
  }
  led_set(LED_RED, true);
}

static void soft_flasher_start(void) {
  print("\n\n\n************************ FLASHER START ************************\n");
  print("MCU UID: "); hexdump((const uint8_t *)UID_BASE, 12);

  enter_bootloader_mode = 0;

  flasher_peripherals_init();

  gpio_usb_init();
  led_init();

  // enable comms
  usb_init();
#ifndef PANDA_BODY
  if (current_board->has_spi) {
    gpio_spi_init();
    spi_init();
  }
#endif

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
