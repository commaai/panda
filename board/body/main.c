#include <stdint.h>
#include <stdbool.h>

#include "board/config.h"
#include "board/drivers/pwm.h"
#include "board/drivers/led.h"
#include "board/drivers/usb.h"
#include "board/early_init.h"
#include "opendbc/safety/safety.h"
#include "board/drivers/can_common.h"
#include "board/drivers/fdcan.h"
#include "board/body/can.h"
#include "board/can_comms.h"
#include "board/body/dotstar.h"
#include "bldc/bldc.h"

#include "board/body/main_comms.h"

#if PERMANENT_FAULTS != 0U
// body has no safety modes
static void fault_safe_state(void) {
}
#endif

static volatile bool ignition = false;
static volatile bool plug_charging = false;

// cppcheck-suppress misra-c2025-dir-1.2 ; not inlined, so nothing uses the FPU before it's enabled
static void __attribute__ ((noinline)) enable_fpu(void) {
  SCB->CPACR |= ((3UL << (10U * 2U)) | (3UL << (11U * 2U)));
}

// called by the reset handler in board/stm32h7/startup_stm32h7x5xx.s
void initialize_hardware_early(void) {
  enable_fpu();
  early_initialization();
}

static void bldc_tim8_handler(void) {
  if ((LEFT_TIM->SR & TIM_SR_UIF) != 0U) {
    LEFT_TIM->SR = ~TIM_SR_UIF;
    bldc_step();
  }
}

static void tick_handler(void) {
  if (TICK_TIMER->SR != 0U) {
    if (can_health[0].transmit_error_cnt >= 128U) {
      (void)llcan_init(CANIF_FROM_CAN_NUM(0));
    }
    static bool led_on = false;
    led_set(LED_RED, led_on);
    led_on = !led_on;
  }
  TICK_TIMER->SR = 0;
}

static void exti15_10_handler(void) {
  if ((EXTI->PR1 & (1UL << CHARGING_DETECT_PIN)) != 0U) {
    EXTI->PR1 = (1UL << CHARGING_DETECT_PIN);
    plug_charging = get_gpio_input(CHARGING_DETECT_PORT, CHARGING_DETECT_PIN);
  }

  if ((EXTI->PR1 & (1UL << IGNITION_SW_PIN)) != 0U) {
    EXTI->PR1 = (1UL << IGNITION_SW_PIN);

    static uint32_t last_press_event_us = 0U;
    const uint32_t debounce_us = 200000U; // 200 ms

    uint32_t now = microsecond_timer_get();
    bool pressed = !get_gpio_input(IGNITION_SW_PORT, IGNITION_SW_PIN);

    if (pressed) {
      if (get_ts_elapsed(now, last_press_event_us) > debounce_us) {
        last_press_event_us = now;
        ignition = !ignition;
        set_gpio_output(OBDC_IGNITION_ON_PORT, OBDC_IGNITION_ON_PIN, ignition);
      }
    }
  }
}

int main(void) {
  disable_interrupts();
  init_interrupts(true);

  clock_init();
  peripherals_init();

  detect_board_type();

  print("MCU UID: "); hexdump((const uint8_t *)UID_BASE, 12);

  current_board->init();

  REGISTER_INTERRUPT(EXTI15_10_IRQn, &exti15_10_handler, 10000U, FAULT_INTERRUPT_RATE_EXTI);
  NVIC_ClearPendingIRQ(EXTI15_10_IRQn);
  nvic_enable(EXTI15_10_IRQn);

  REGISTER_INTERRUPT(TIM8_UP_TIM13_IRQn, &bldc_tim8_handler, 100000U, FAULT_INTERRUPT_RATE_TICK);
  NVIC_ClearPendingIRQ(TIM8_UP_TIM13_IRQn);
  nvic_enable(TIM8_UP_TIM13_IRQn);

  REGISTER_INTERRUPT(TICK_TIMER_IRQ, &tick_handler, 10U, FAULT_INTERRUPT_RATE_TICK);

  led_init();
  microsecond_timer_init();
  tick_timer_init();
  usb_init();
  body_can_init();
  dotstar_init();
  bldc_init();
  enable_interrupts();

  plug_charging = get_gpio_input(CHARGING_DETECT_PORT, CHARGING_DETECT_PIN);

  while (true) {
    uint32_t now = microsecond_timer_get();
    bool charging = plug_charging;
    bool ignition_on = ignition;
    if (charging) {
      motor_set_enable(false);
      dotstar_apply_breathe((dotstar_rgb_t){255U, 40U, 0U}, now, 2000000U);
    } else if (ignition_on) {
      dotstar_run_rainbow(now);
    } else {
      dotstar_apply_breathe((dotstar_rgb_t){0U, 255U, 10U}, now, 1500000U);
    }

    if (ignition_on) {
      motor_set_enable(true);
      body_can_periodic(now, charging);
    } else {
      motor_set_enable(false);
    }

    dotstar_show();
  }

}
