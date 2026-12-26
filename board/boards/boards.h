#ifndef BOARD_BOARDS_BOARDS_H
#define BOARD_BOARDS_BOARDS_H

#include "board_declarations.h"

// ******************** Prototypes ********************
// in red.h, tres.h, cuatro.h and fake_siren.h, which use current_board
static void red_init(void);
static void red_enable_can_transceiver(uint8_t transceiver, bool enabled);
static void red_set_can_mode(uint8_t mode);
static uint32_t red_read_voltage_mV(void);

static void tres_init(void);
static void tres_enable_can_transceiver(uint8_t transceiver, bool enabled);
static void tres_set_fan_enabled(bool enabled);
static void tres_set_ir_power(uint8_t percentage);
static void tres_set_bootkick(BootState state);
static bool tres_read_som_gpio(void);
static void fake_i2c_siren_set(bool enabled);

static void cuatro_init(void);
static void cuatro_enable_can_transceiver(uint8_t transceiver, bool enabled);
static uint32_t cuatro_read_voltage_mV(void);
static uint32_t cuatro_read_current_mA(void);
static void cuatro_set_fan_enabled(bool enabled);
static void cuatro_set_bootkick(BootState state);
static void cuatro_set_amp_enabled(bool enabled);
static void fake_siren_set(bool enabled);

// ********************** Boards **********************
static const harness_configuration red_harness_config = {
  .GPIO_SBU1 = GPIOC,
  .GPIO_SBU2 = GPIOA,
  .GPIO_relay_SBU1 = GPIOC,
  .GPIO_relay_SBU2 = GPIOC,
  .pin_SBU1 = 4,
  .pin_SBU2 = 1,
  .pin_relay_SBU1 = 10,
  .pin_relay_SBU2 = 11,
  .adc_signal_SBU1 = ADC_CHANNEL_DEFAULT(ADC1, 4),
  .adc_signal_SBU2 = ADC_CHANNEL_DEFAULT(ADC1, 17)
};

static const harness_configuration tres_harness_config = {
  .GPIO_SBU1 = GPIOC,
  .GPIO_SBU2 = GPIOA,
  .GPIO_relay_SBU1 = GPIOA,
  .GPIO_relay_SBU2 = GPIOA,
  .pin_SBU1 = 4,
  .pin_SBU2 = 1,
  .pin_relay_SBU1 = 8,
  .pin_relay_SBU2 = 3,
  .adc_signal_SBU1 = ADC_CHANNEL_DEFAULT(ADC1, 4),
  .adc_signal_SBU2 = ADC_CHANNEL_DEFAULT(ADC1, 17)
};

static const harness_configuration cuatro_harness_config = {
  .GPIO_SBU1 = GPIOC,
  .GPIO_SBU2 = GPIOA,
  .GPIO_relay_SBU1 = GPIOA,
  .GPIO_relay_SBU2 = GPIOA,
  .pin_SBU1 = 4,
  .pin_SBU2 = 1,
  .pin_relay_SBU1 = 9,
  .pin_relay_SBU2 = 3,
  .adc_signal_SBU1 = ADC_CHANNEL_DEFAULT(ADC1, 4),
  .adc_signal_SBU2 = ADC_CHANNEL_DEFAULT(ADC1, 17)
};

static const board boards[3] = {
  [BOARD_RED] = {
    .set_bootkick = &unused_set_bootkick,
    .harness_config = &red_harness_config,
    .has_spi = false,
    .has_fan = false,
    .avdd_mV = 3300U,
    .fan_enable_cooldown_time = 0U,
    .init = &red_init,
    .enable_can_transceiver = &red_enable_can_transceiver,
    .led_GPIO = {GPIOE, GPIOE, GPIOE},
    .led_pin = {4, 3, 2},
    .set_can_mode = &red_set_can_mode,
    .read_voltage_mV = &red_read_voltage_mV,
    .read_current_mA = &unused_read_current,
    .set_fan_enabled = &unused_set_fan_enabled,
    .set_ir_power = &unused_set_ir_power,
    .set_siren = &unused_set_siren,
    .read_som_gpio = &unused_read_som_gpio,
    .set_amp_enabled = &unused_set_amp_enabled
  },
  [BOARD_TRES] = {
    .harness_config = &tres_harness_config,
    .has_spi = true,
    .has_fan = true,
    .avdd_mV = 1800U,
    .fan_enable_cooldown_time = 3U,
    .init = &tres_init,
    .enable_can_transceiver = &tres_enable_can_transceiver,
    .led_GPIO = {GPIOE, GPIOE, GPIOE},
    .led_pin = {4, 3, 2},
    .set_can_mode = &red_set_can_mode,
    .read_voltage_mV = &red_read_voltage_mV,
    .read_current_mA = &unused_read_current,
    .set_fan_enabled = &tres_set_fan_enabled,
    .set_ir_power = &tres_set_ir_power,
    .set_siren = &fake_i2c_siren_set,
    .set_bootkick = &tres_set_bootkick,
    .read_som_gpio = &tres_read_som_gpio,
    .set_amp_enabled = &unused_set_amp_enabled
  },
  [BOARD_CUATRO] = {
    .harness_config = &cuatro_harness_config,
    .has_spi = true,
    .has_fan = true,
    .avdd_mV = 1800U,
    .fan_enable_cooldown_time = 3U,
    .init = &cuatro_init,
    .enable_can_transceiver = &cuatro_enable_can_transceiver,
    .led_GPIO = {GPIOC, GPIOC, GPIOC},
    .led_pin = {6, 7, 9},
    .led_pwm_channels = {1, 2, 4},
    .set_can_mode = &red_set_can_mode,
    .read_voltage_mV = &cuatro_read_voltage_mV,
    .read_current_mA = &cuatro_read_current_mA,
    .set_fan_enabled = &cuatro_set_fan_enabled,
    .set_ir_power = &unused_set_ir_power,
    .set_siren = &fake_siren_set,
    .set_bootkick = &cuatro_set_bootkick,
    .read_som_gpio = &tres_read_som_gpio,
    .set_amp_enabled = &cuatro_set_amp_enabled
  },
};

// detect_board_type() sets it before the first use. Not NULL until then, reading address 0 (ITCM) wouldn't fault
static const board *current_board = &boards[BOARD_RED];

#endif  // BOARD_BOARDS_BOARDS_H
