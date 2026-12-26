#ifndef BOARD_BOARDS_BOOTSTUB_H
#define BOARD_BOARDS_BOOTSTUB_H

// The bootstub only uses the LEDs of a board, and SPI if it has it
typedef struct {
  GPIO_TypeDef * const led_GPIO[3];
  const uint8_t led_pin[3];
  const uint8_t led_pwm_channels[3]; // leave at 0 to disable PWM
  const bool has_spi;
} board;

static const board boards[3] = {
  [BOARD_RED] = {.led_GPIO = {GPIOE, GPIOE, GPIOE}, .led_pin = {4, 3, 2}, .has_spi = false},
  [BOARD_TRES] = {.led_GPIO = {GPIOE, GPIOE, GPIOE}, .led_pin = {4, 3, 2}, .has_spi = true},
  [BOARD_CUATRO] = {.led_GPIO = {GPIOC, GPIOC, GPIOC}, .led_pin = {6, 7, 9}, .led_pwm_channels = {1, 2, 4}, .has_spi = true},
};

static const board *current_board = &boards[BOARD_RED];

#endif  // BOARD_BOARDS_BOOTSTUB_H
