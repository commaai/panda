#ifndef BOARD_DRIVERS_LED_H
#define BOARD_DRIVERS_LED_H


#define LED_RED 0U
#define LED_GREEN 1U
#define LED_BLUE 2U

#define LED_PWM_POWER 2U

static void led_set(uint8_t color, bool enabled) {
  // cppcheck-suppress [misra-c2025-14.3, misra-c2025-2.1] ; only cuatro has PWM channels for its LEDs: always 0 in the body build, not in the panda build
  if (current_board->led_pwm_channels[color] != 0U) {
    pwm_set(TIM3, current_board->led_pwm_channels[color], 100U - (enabled ? LED_PWM_POWER : 0U));
  } else {
    set_gpio_output(current_board->led_GPIO[color], current_board->led_pin[color], !enabled);
  }
}

static void led_init(void) {
  for (uint8_t i = 0U; i<3U; i++){
    set_gpio_pullup(current_board->led_GPIO[i], current_board->led_pin[i], PULL_NONE);
    set_gpio_open_drain(current_board->led_GPIO[i], current_board->led_pin[i]);

    // cppcheck-suppress [misra-c2025-14.3, misra-c2025-2.1] ; only cuatro has PWM channels for its LEDs: always 0 in the body build, not in the panda build
    if (current_board->led_pwm_channels[i] != 0U) {
      set_gpio_alternate(current_board->led_GPIO[i], current_board->led_pin[i], GPIO_AF2_TIM3);
      pwm_init(TIM3, current_board->led_pwm_channels[i]);
    } else {
      set_gpio_mode(current_board->led_GPIO[i], current_board->led_pin[i], MODE_OUTPUT);
    }

    led_set(i, false);
  }
}

#endif  // BOARD_DRIVERS_LED_H
