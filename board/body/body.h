#ifndef BOARD_BODY_BODY_H
#define BOARD_BODY_BODY_H

#include <stdbool.h>
#include <stdint.h>
#include "board/can.h"
#include "board/body/bldc/bldc_defs.h"

#ifndef BOOTSTUB
// Motor control
static volatile uint16_t batt_voltage_raw = 0U;
static volatile uint16_t batt_percentage = 0U;
static volatile int rpm_left = 0;
static volatile int rpm_right = 0;
static volatile bool enable_motors = false;  // initially motors are disabled for safety

static void motor_set_enable(bool enable);
static float motor_encoder_get_speed_rpm(uint8_t motor);
static uint8_t motor_get_error_code(uint8_t motor);
static void bldc_init(void);
static void bldc_step(void);

// CAN communication
static void body_can_rx(const CANPacket_t *msg);
static void body_can_init(void);
static void body_can_periodic(uint32_t now, bool ignition_on, bool charging);

// Status LEDs
typedef struct {
  uint8_t r;
  uint8_t g;
  uint8_t b;
} dotstar_rgb_t;

static void dotstar_init(void);
static void dotstar_show(void);
static void dotstar_run_rainbow(uint32_t now_us);
static void dotstar_apply_breathe(dotstar_rgb_t color, uint32_t now_us, uint32_t cycle_us);
#endif

#endif  // BOARD_BODY_BODY_H
