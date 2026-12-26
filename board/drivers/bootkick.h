#ifndef BOARD_DRIVERS_BOOTKICK_H
#define BOARD_DRIVERS_BOOTKICK_H

#include "board/drivers/drivers.h"

static bool bootkick_reset_triggered = false;

static void bootkick_tick(bool ignition, bool recent_heartbeat) {
  static uint8_t waiting_to_boot_countdown = 0;
  static uint8_t boot_reset_countdown = 0;
  static uint8_t bootkick_harness_status_prev = HARNESS_STATUS_NC;
  static bool bootkick_ign_prev = false;
  static BootState kick_state = BOOT_BOOTKICK;
  BootState kick_state_prev = kick_state;
  const bool harness_inserted = (harness.status != bootkick_harness_status_prev) && (harness.status != HARNESS_STATUS_NC);

  if ((ignition && !bootkick_ign_prev) || harness_inserted) {
    // bootkick on rising edge of ignition or harness insertion
    kick_state = BOOT_BOOTKICK;
  } else if (recent_heartbeat) {
    // disable bootkick once openpilot is up
    kick_state = BOOT_STANDBY;
  } else {
    // no change
  }

  /*
    Ensure SOM boots in case it goes into QDL mode. Reset behavior:
    * shouldn't trigger on the first boot after power-on
    * only try reset once per bootkick, i.e. don't keep trying until booted
    * only try once per panda boot, since openpilot will reset panda on startup
    * once BOOT_RESET is triggered, it stays until countdown is finished
  */
  if (!bootkick_reset_triggered && (kick_state == BOOT_BOOTKICK) && (kick_state_prev == BOOT_STANDBY)) {
    waiting_to_boot_countdown = 20U;
  }
  if (waiting_to_boot_countdown > 0U) {
    if (current_board->read_som_gpio() || (kick_state != BOOT_BOOTKICK)) {
      waiting_to_boot_countdown = 0U;
    } else {
      // try a reset
      if (waiting_to_boot_countdown == 1U) {
        boot_reset_countdown = 5U;
      }
    }
  }

  // handle reset state
  if (boot_reset_countdown > 0U) {
    kick_state = BOOT_RESET;
    bootkick_reset_triggered = true;
  } else {
    if (kick_state == BOOT_RESET) {
      kick_state = BOOT_BOOTKICK;
    }
  }

  // update state
  bootkick_ign_prev = ignition;
  bootkick_harness_status_prev = harness.status;
  if (waiting_to_boot_countdown > 0U) {
    waiting_to_boot_countdown--;
  }
  if (boot_reset_countdown > 0U) {
    boot_reset_countdown--;
  }
  current_board->set_bootkick(kick_state);
}

#endif  // BOARD_DRIVERS_BOOTKICK_H
