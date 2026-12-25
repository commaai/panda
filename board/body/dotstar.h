#ifndef BOARD_BODY_DOTSTAR_H
#define BOARD_BODY_DOTSTAR_H

#include "board/config.h"
#include "board/body/body.h"
#include <stdbool.h>
#include <stdint.h>

#include "board/body/boards/board_declarations.h"

#define DOTSTAR_LED_COUNT 10U
#define DOTSTAR_GLOBAL_BRIGHTNESS_MAX 31U

typedef struct {
  uint8_t global_brightness;
  dotstar_rgb_t pixels[DOTSTAR_LED_COUNT];
} dotstar_state_t;

static dotstar_state_t dotstar_state = {
  .global_brightness = DOTSTAR_GLOBAL_BRIGHTNESS_MAX,
};

static inline void dotstar_set_clk(bool high) {
  if (high) {
    DOTSTAR_CLK_PORT->BSRR = 1UL << DOTSTAR_CLK_PIN;
  } else {
    DOTSTAR_CLK_PORT->BSRR = 1UL << (DOTSTAR_CLK_PIN + 16U);
  }
}

static inline void dotstar_set_data(bool high) {
  if (high) {
    DOTSTAR_DATA_PORT->BSRR = 1UL << DOTSTAR_DATA_PIN;
  } else {
    DOTSTAR_DATA_PORT->BSRR = 1UL << (DOTSTAR_DATA_PIN + 16U);
  }
}

static inline void dotstar_write_byte(uint8_t value) {
  // most significant bit first
  for (uint8_t mask = 0x80U; mask != 0U; mask >>= 1U) {
    dotstar_set_data((value & mask) != 0U);
    delay(15);
    dotstar_set_clk(true);
    delay(15);
    dotstar_set_clk(false);
    delay(15);
  }
}

static inline void dotstar_send_start_frame(void) {
  for (uint8_t i = 0U; i < 4U; i++) {
    dotstar_write_byte(0x00U);
  }
}

static inline void dotstar_send_end_frame(void) {
  // at least a clock edge for every two LEDs
  for (uint16_t i = 0U; i < DOTSTAR_LED_COUNT; i++) {
    dotstar_write_byte(0xFFU);
  }
}

static void dotstar_show(void) {
  dotstar_send_start_frame();

  uint8_t prefix = (uint8_t)(0xE0U | dotstar_state.global_brightness);
  for (uint16_t i = 0U; i < DOTSTAR_LED_COUNT; i++) {
    const dotstar_rgb_t *pixel = &dotstar_state.pixels[i];
    dotstar_write_byte(prefix);
    dotstar_write_byte(pixel->b);
    dotstar_write_byte(pixel->g);
    dotstar_write_byte(pixel->r);
  }

  dotstar_send_end_frame();
}

static void set_gpio_push_pull(GPIO_TypeDef *GPIO, unsigned int pin) {
  register_clear_bits(&(GPIO->OTYPER), (1UL << pin));
}

static void dotstar_init(void) {
  set_gpio_pullup(DOTSTAR_CLK_PORT, DOTSTAR_CLK_PIN, PULL_NONE);
  set_gpio_push_pull(DOTSTAR_CLK_PORT, DOTSTAR_CLK_PIN);
  set_gpio_mode(DOTSTAR_CLK_PORT, DOTSTAR_CLK_PIN, MODE_OUTPUT);
  register_set(&(DOTSTAR_CLK_PORT->OSPEEDR), GPIO_OSPEEDR_OSPEED5, GPIO_OSPEEDR_OSPEED5_Msk);
  dotstar_set_clk(false);

  set_gpio_pullup(DOTSTAR_DATA_PORT, DOTSTAR_DATA_PIN, PULL_NONE);
  set_gpio_push_pull(DOTSTAR_DATA_PORT, DOTSTAR_DATA_PIN);
  set_gpio_mode(DOTSTAR_DATA_PORT, DOTSTAR_DATA_PIN, MODE_OUTPUT);
  register_set(&(DOTSTAR_DATA_PORT->OSPEEDR), GPIO_OSPEEDR_OSPEED5, GPIO_OSPEEDR_OSPEED5_Msk);
  dotstar_set_data(false);

  dotstar_state.global_brightness = DOTSTAR_GLOBAL_BRIGHTNESS_MAX;

  for (uint16_t i = 0U; i < DOTSTAR_LED_COUNT; i++) {
    dotstar_state.pixels[i].r = 0U;
    dotstar_state.pixels[i].g = 0U;
    dotstar_state.pixels[i].b = 0U;
  }

  dotstar_show();
}

static inline void dotstar_fill(dotstar_rgb_t color) {
  for (uint16_t i = 0U; i < DOTSTAR_LED_COUNT; i++) {
    dotstar_state.pixels[i] = color;
  }
}

static inline void dotstar_set_global_brightness(uint8_t brightness) {
  dotstar_state.global_brightness = (brightness > DOTSTAR_GLOBAL_BRIGHTNESS_MAX) ? DOTSTAR_GLOBAL_BRIGHTNESS_MAX : brightness;
}

// hue is 0 to 764
static inline dotstar_rgb_t dotstar_hue_to_rgb(uint32_t hue) {
  dotstar_rgb_t color = {0};
  if (hue < 255U) {
    color.r = (uint8_t)(255U - hue);
    color.g = (uint8_t)hue;
  } else if (hue < 510U) {
    color.g = (uint8_t)(510U - hue);
    color.b = (uint8_t)(hue - 255U);
  } else {
    color.r = (uint8_t)(hue - 510U);
    color.b = (uint8_t)(765U - hue);
  }
  return color;
}

static void dotstar_run_rainbow(uint32_t now_us) {
  uint32_t brightness_phase = (now_us / 40000U) % 62U;
  uint32_t brightness = (brightness_phase <= 31U) ? (brightness_phase + 1U) : (62U - brightness_phase);
  dotstar_set_global_brightness((uint8_t)brightness);

  uint32_t base_hue = (now_us / 10000U) % 765U;
  for (uint16_t i = 0U; i < DOTSTAR_LED_COUNT; i++) {
    uint32_t hue = (base_hue + ((uint32_t)i * 70U)) % 765U;
    dotstar_state.pixels[i] = dotstar_hue_to_rgb(hue);
  }
}

// cycle_us is at least 2
static void dotstar_apply_breathe(dotstar_rgb_t color, uint32_t now_us, uint32_t cycle_us) {
  uint32_t phase = now_us % cycle_us;
  uint32_t half_cycle = cycle_us / 2U;
  uint32_t amplitude = (phase <= half_cycle) ? phase : (cycle_us - phase);
  uint32_t scale = min_u32((amplitude * 255U) / half_cycle, 255U);

  uint32_t r = ((uint32_t)color.r * scale) / 255U;
  uint32_t g = ((uint32_t)color.g * scale) / 255U;
  uint32_t b = ((uint32_t)color.b * scale) / 255U;
  dotstar_rgb_t scaled = {.r = (uint8_t)r, .g = (uint8_t)g, .b = (uint8_t)b};

  dotstar_set_global_brightness(DOTSTAR_GLOBAL_BRIGHTNESS_MAX);
  dotstar_fill(scaled);
}

#endif  // BOARD_BODY_DOTSTAR_H
