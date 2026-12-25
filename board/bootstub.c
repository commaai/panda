#define VERS_TAG 0x53524556U
#define MIN_VERSION 2U

// ********************* Includes *********************
#include "board/config.h"

#include "board/drivers/pwm.h"
#include "board/drivers/led.h"
#include "board/drivers/usb.h"

#include "board/early_init.h"
#include "board/provision.h"

#include "board/crypto/rsa.h"
#include "board/crypto/sha.h"

#include "board/obj/cert.h"
#include "board/flasher.h"

// linker symbol, see stm32h7x5_flash.ld. the app's length in bytes, its vector table, and the signature at its end
extern const uint8_t app_start[APP_FLASH_SIZE];

typedef void (*app_reset_handler)(void);

// called by the reset handler in board/stm32h7/startup_stm32h7x5xx.s
void initialize_hardware_early(void);
void initialize_hardware_early(void) {
  early_initialization();
}

#if PERMANENT_FAULTS != 0U
// no CAN or safety mode in the bootstub
static void fault_safe_state(void) {
}
#endif

static bool app_verify(void) {
  bool ret = false;

  // validate length, the version is in the last bytes of the signed area
  uint32_t len;
  BYTE_ARRAY_TO_WORD(len, &app_start[0]);
  if ((len >= 12U) && (len <= (APP_FLASH_SIZE - (uint32_t)RSANUMBYTES))) {
    // compute SHA hash, without the length word
    uint32_t signed_len = len - 4U;
    uint8_t digest[SHA_DIGEST_SIZE] = {0};
    (void)SHA_hash(&app_start[4], (int)signed_len, digest);

    uint32_t tag;
    uint32_t version;
    BYTE_ARRAY_TO_WORD(tag, &app_start[len - 8U]);
    BYTE_ARRAY_TO_WORD(version, &app_start[len - 4U]);
    if ((tag == VERS_TAG) && (version >= MIN_VERSION)) {
      // verify RSA signature
      ret = RSA_verify(&release_rsa_key, &app_start[len], RSANUMBYTES, digest, SHA_DIGEST_SIZE) != 0;

      // allow debug if built from source
#ifdef ALLOW_DEBUG
      if (!ret) {
        ret = RSA_verify(&debug_rsa_key, &app_start[len], RSANUMBYTES, digest, SHA_DIGEST_SIZE) != 0;
      }
#endif
    }
  }
  return ret;
}

int main(void) {
  // Init interrupt table
  init_interrupts(true);

  disable_interrupts();
  clock_init();
  detect_board_type();

  if (enter_bootloader_mode == ENTER_SOFTLOADER_MAGIC) {
    enter_bootloader_mode = 0;
    soft_flasher_start();
  }

  if (app_verify()) {
    // jump to flash
    app_reset_handler app_reset = *(const app_reset_handler *)(APP_START_ADDRESS + 4U);
    if (app_reset != NULL) {
      app_reset();
    }
  } else {
    soft_flasher_start();
  }
  return 0;
}
