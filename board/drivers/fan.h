#ifndef BOARD_DRIVERS_FAN_H
#define BOARD_DRIVERS_FAN_H

#include "board/drivers/drivers.h"
#include "board/drivers/pwm.h"

struct fan_state_t {
  uint16_t tach_counter;
  uint16_t rpm;
  uint8_t power;
  uint8_t cooldown_counter;
};

static uint8_t clamp_u8(uint8_t x, uint8_t low, uint8_t high) {
  return (x > high) ? high : ((x < low) ? low : x);
}

// defined in llfan.h, which is included after this
static void llfan_init(void);

static struct fan_state_t fan_state = {0};

#define FAN_TICK_FREQ 8U

static void fan_set_power(uint8_t percentage) {
  if (percentage > 0U) {
    fan_state.power = clamp_u8(percentage, 20U, 100U);
  } else {
    fan_state.power = 0U;
  }
}

static void fan_init(void) {
  fan_state.cooldown_counter = current_board->fan_enable_cooldown_time * FAN_TICK_FREQ;
  llfan_init();
}

// Call this at FAN_TICK_FREQ
static void fan_tick(void) {
  if (current_board->has_fan) {
    // Measure fan RPM
    uint16_t fan_rpm_fast = fan_state.tach_counter * (60U * FAN_TICK_FREQ / 4U);   // 4 interrupts per rotation
    fan_state.tach_counter = 0U;
    fan_state.rpm = (fan_rpm_fast + (3U * fan_state.rpm)) / 4U;

    // Cooldown counter to prevent noise on tachometer line.
    if (fan_state.power > 0U) {
      fan_state.cooldown_counter = current_board->fan_enable_cooldown_time * FAN_TICK_FREQ;
    } else {
      if (fan_state.cooldown_counter > 0U) {
        fan_state.cooldown_counter--;
      }
    }

    // Set PWM and enable line
    pwm_set(TIM3, 3, fan_state.power);
    current_board->set_fan_enabled((fan_state.power > 0U) || (fan_state.cooldown_counter > 0U));
  }
}

#endif  // BOARD_DRIVERS_FAN_H
