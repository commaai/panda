#define VERS_TAG 0x53524556U
#define MIN_VERSION 2U

// ********************* Includes *********************
#include "board/config.h"

#include "board/drivers/pwm.h"
#include "board/drivers/led.h"
#include "board/drivers/usb.h"

#include "board/early_init.h"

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

// the version is in the last bytes of the signed area and the signature follows it
static bool verify_app(void) {
  static RSAPublicKey release_rsa_key = RELEASE_RSA_KEY;
#ifdef ALLOW_DEBUG
  static RSAPublicKey debug_rsa_key = DEBUG_RSA_KEY;
#endif

  bool valid = false;
  const uint8_t *app = (const uint8_t *)app_start;
  uint32_t len = app_start[0];
  if ((len >= 12U) && (len <= (APP_FLASH_SIZE - RSANUMBYTES))) {
    // compute SHA hash
    uint8_t digest[SHA_DIGEST_SIZE] = {0};
    SHA_CTX ctx = {0};
    SHA_init(&ctx);
    for (uint32_t i = 4U; i < len; i++) {
      SHA_update(&ctx, app[i]);
    }
    SHA_final(&ctx, digest);

    // verify version, last bytes in the signed area
    if ((read_u32(app, APP_FLASH_SIZE, len - 8U) == VERS_TAG) && (read_u32(app, APP_FLASH_SIZE, len - 4U) >= MIN_VERSION)) {
      // verify RSA signature
      valid = RSA_verify(&release_rsa_key, &app[len], RSANUMBYTES, digest, SHA_DIGEST_SIZE);

      // allow debug if built from source
#ifdef ALLOW_DEBUG
      if (!valid) {
        valid = RSA_verify(&debug_rsa_key, &app[len], RSANUMBYTES, digest, SHA_DIGEST_SIZE);
      }
#endif
    }
  }
  return valid;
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

  if (verify_app()) {
    jump_to_image(app_start);
  }

  // here is a failure
  soft_flasher_start();
}
