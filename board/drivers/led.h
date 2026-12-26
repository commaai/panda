#ifndef BOARD_DRIVERS_LED_H
#define BOARD_DRIVERS_LED_H

// the body has no PWM channels for its LEDs
#ifndef PANDA_BODY
#include "board/drivers/pwm.h"
#endif

#define LED_RED 0U
#define LED_GREEN 1U
#define LED_BLUE 2U

#ifndef PANDA_BODY
#define LED_PWM_POWER 2U
#endif

static void led_set(uint8_t color, bool enabled) {
#ifndef PANDA_BODY
  if (current_board->led_pwm_channels[color] != 0U) {
    pwm_set(TIM3, current_board->led_pwm_channels[color], 100U - (enabled ? LED_PWM_POWER : 0U));
  } else
#endif
  {
    set_gpio_output(current_board->led_GPIO[color], current_board->led_pin[color], !enabled);
  }
}

static void led_init_color(uint8_t color) {
  set_gpio_pullup(current_board->led_GPIO[color], current_board->led_pin[color], PULL_NONE);
  set_gpio_open_drain(current_board->led_GPIO[color], current_board->led_pin[color]);

#ifndef PANDA_BODY
  if (current_board->led_pwm_channels[color] != 0U) {
    set_gpio_alternate(current_board->led_GPIO[color], current_board->led_pin[color], GPIO_AF2_TIM3);
    pwm_init(TIM3, current_board->led_pwm_channels[color]);
  } else
#endif
  {
    set_gpio_mode(current_board->led_GPIO[color], current_board->led_pin[color], MODE_OUTPUT);
  }

  led_set(color, false);
}

static void led_init(void) {
  led_init_color(LED_RED);
  led_init_color(LED_GREEN);
  led_init_color(LED_BLUE);
}

#endif  // BOARD_DRIVERS_LED_H
