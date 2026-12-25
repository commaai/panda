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

// called by the reset handler in board/stm32h7/startup_stm32h7x5xx.s
void initialize_hardware_early(void) {
  early_initialization();
}

#if PERMANENT_FAULTS != 0U
// no CAN or safety mode in the bootstub
static void fault_safe_state(void) {
}
#endif

typedef void (*app_reset_handler)(void);

// cppcheck-suppress-begin misra-c2025-15.1 ; every failed check goes to the soft flasher, and none can fall through to the jump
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

  // validate length, the version is in the last bytes of the signed area and the signature follows it
  // cppcheck-suppress misra-c2025-11.3 ; the bytes of the app
  const uint8_t *app = (const uint8_t *)app_start;
  uint32_t len = app_start[0];
  if ((len < 12U) || (len > (APP_FLASH_SIZE - (uint32_t)RSANUMBYTES))) {
    goto fail;
  }

  // compute SHA hash
  uint8_t digest[SHA_DIGEST_SIZE] = {0};
  // cppcheck-suppress [misra-c2025-1.3, misra-c2025-18.1] ; len is checked above, app_start covers the whole app
  (void)SHA_hash(&app[4], (int32_t)len - 4, digest);

  // verify version, last bytes in the signed area
  uint32_t vers[2] = {0};
  // cppcheck-suppress misra-c2025-18.1 ; len is checked above, app_start covers the whole app
  (void)memcpy(vers, &app[len - sizeof(vers)], sizeof(vers));
  if ((vers[0] != VERS_TAG) || (vers[1] < MIN_VERSION)) {
    goto fail;
  }

  // verify RSA signature
  // cppcheck-suppress misra-c2025-18.1 ; len is checked above, app_start covers the whole app
  if (RSA_verify(&release_rsa_key, &app[len], RSANUMBYTES, digest, SHA_DIGEST_SIZE) != 0) {
    goto good;
  }

  // allow debug if built from source
#ifdef ALLOW_DEBUG
  // cppcheck-suppress misra-c2025-18.1 ; len is checked above, app_start covers the whole app
  if (RSA_verify(&debug_rsa_key, &app[len], RSANUMBYTES, digest, SHA_DIGEST_SIZE) != 0) {
    goto good;
  }
#endif

// here is a failure
fail:
  soft_flasher_start();
good:
  {
    // jump to flash
    app_reset_handler app_reset = *(const app_reset_handler *)(APP_START_ADDRESS + 4U);
    // cppcheck-suppress misra-c2025-1.3 ; the reset vector of a verified app
    app_reset();
  }
  return 0;
}
// cppcheck-suppress-end misra-c2025-15.1
