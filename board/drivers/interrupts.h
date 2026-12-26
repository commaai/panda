#ifndef BOARD_DRIVERS_INTERRUPTS_H
#define BOARD_DRIVERS_INTERRUPTS_H

#include "board/drivers/drivers.h"

static void unused_interrupt_handler(void) {
  // Something is wrong if this handler is called!
#ifndef BOOTSTUB
  print("Unused interrupt handler called!\n");
#endif
  fault_occurred_value(FAULT_UNUSED_INTERRUPT_HANDLED, __get_IPSR());
}

static interrupt interrupts[NUM_INTERRUPTS] = {0};

#ifndef BOOTSTUB
// NVIC_SM_0: every IRQ enable goes through nvic_enable/nvic_disable, except the stop mode wakeups, which exit through a reset
static uint32_t nvic_expected[8] = {0};
#endif

static void nvic_enable(IRQn_Type irq) {
  ENTER_CRITICAL();
#ifndef BOOTSTUB
  nvic_expected[(uint32_t)irq >> 5U] |= (1UL << ((uint32_t)irq & 0x1FU));
#endif
  NVIC_EnableIRQ(irq);
  EXIT_CRITICAL();
}

static void nvic_disable(IRQn_Type irq) {
  ENTER_CRITICAL();
#ifndef BOOTSTUB
  nvic_expected[(uint32_t)irq >> 5U] &= ~(1UL << ((uint32_t)irq & 0x1FU));
#endif
  NVIC_DisableIRQ(irq);
  EXIT_CRITICAL();
}

#ifndef BOOTSTUB
// logs the first divergent IRQ, 0x100 added if it's the priority
static void nvic_check(void) {
  uint32_t diff = 0U;
  uint32_t first = 0U;
  for (uint8_t i = 0U; i < 8U; i++) {
    uint32_t d = NVIC->ISER[i] ^ nvic_expected[i];
    if ((diff == 0U) && (d != 0U)) {
      first = ((uint32_t)i * 32U) + __CLZ(__RBIT(d));
    }
    diff |= d;
  }
  // nothing sets a priority, all IRQs stay at 0
  for (uint8_t i = 0U; i < 240U; i++) {
    if (diff == 0U) {
      if (NVIC->IP[i] != 0U) {
        first = 0x100U + (uint32_t)i;
      }
    }
    diff |= NVIC->IP[i];
  }
  if (diff != 0U) {
    fault_occurred_value(FAULT_REGISTER_DIVERGENT, first);
  }
}
#endif

static bool check_interrupt_rate = false;

#ifndef BOOTSTUB
static uint32_t idle_time = 0U;
static uint32_t busy_time = 0U;
static float interrupt_load = 0.0f;
#endif

static void handle_interrupt(IRQn_Type irq_type){
#ifndef BOOTSTUB
  static uint8_t interrupt_depth = 0U;
  static uint32_t last_time = 0U;
  ENTER_CRITICAL();
  if (interrupt_depth == 0U) {
    uint32_t time = microsecond_timer_get();
    idle_time += get_ts_elapsed(time, last_time);
    last_time = time;
  }
  interrupt_depth += 1U;
  EXIT_CRITICAL();
#endif

  interrupts[irq_type].call_counter++;
  void (*handler)(void) = interrupts[irq_type].handler;
  if (handler != NULL) {
    handler();
  } else {
    // init_interrupts sets all handlers before any interrupt is enabled, so the table is damaged
    raise_hardfault();
  }

  // Check that the interrupts don't fire too often
  if (check_interrupt_rate && (interrupts[irq_type].call_counter > interrupts[irq_type].max_call_rate)) {
    fault_occurred(interrupts[irq_type].call_rate_fault);
  }

#ifndef BOOTSTUB
  ENTER_CRITICAL();
  interrupt_depth -= 1U;
  if (interrupt_depth == 0U) {
    uint32_t time = microsecond_timer_get();
    busy_time += get_ts_elapsed(time, last_time);
    last_time = time;
  }
  EXIT_CRITICAL();
#endif
}

#ifndef BOOTSTUB
static uint32_t interrupt_timer_windows = 0U;
#endif

// Every second
static void interrupt_timer_handler(void) {
  static timer_check_t interrupt_timer_period = {0};
  if (INTERRUPT_TIMER->SR != 0U) {
    // cleared first, a flag cleared on the way out can retrigger the vector
    INTERRUPT_TIMER->SR = 0;
#ifndef BOOTSTUB
    interrupt_timer_windows += 1U;
#endif
    uint32_t dt = 0U;
    if (timer_check(&interrupt_timer_period, &dt)) {
      fault_occurred_value(FAULT_TIMER, dt);
    }
    for (uint16_t i = 0U; i < NUM_INTERRUPTS; i++) {
#ifndef BOOTSTUB
      // Log IRQ call rate faults
      if (check_interrupt_rate && (interrupts[i].call_counter > interrupts[i].max_call_rate)) {
        print("Interrupt 0x"); puth(i); print(" fired too often (0x"); puth(interrupts[i].call_counter); print("/s)!\n");
      }

      // the first window spans boot
      if (check_interrupt_rate && (interrupt_timer_windows > 1U) && (interrupts[i].call_counter < interrupts[i].min_call_rate)) {
        print("Interrupt 0x"); puth(i); print(" stopped firing (0x"); puth(interrupts[i].call_counter); print("/s)!\n");
        fault_occurred(FAULT_INTERRUPT_MISSING);
      }

      interrupts[i].call_rate = interrupts[i].call_counter;
#endif

      // Reset interrupt counters
      interrupts[i].call_counter = 0U;
    }

#ifndef BOOTSTUB
    // Calculate interrupt load
    uint32_t total_time = busy_time + idle_time;
    interrupt_load = (total_time > 0U) ? ((float)busy_time / (float)total_time) : 0.0f;
    idle_time = 0U;
    busy_time = 0U;
#endif
  } else {
    // TIM6 shares the vector with the DAC, which has no interrupts enabled
    fault_occurred_value(FAULT_UNUSED_INTERRUPT_HANDLED, __get_IPSR());
  }
}

#ifndef BOOTSTUB
// called at 1Hz from the tick, one miss is normal since the two timers drift
static void interrupt_timer_check(void) {
  static uint32_t last_windows = 0U;
  static uint32_t misses = 0U;
  misses = (interrupt_timer_windows == last_windows) ? (misses + 1U) : 0U;
  last_windows = interrupt_timer_windows;
  if (check_interrupt_rate && (misses >= 2U)) {
    fault_occurred(FAULT_INTERRUPT_MISSING);
  }
}
#endif

static void init_interrupts(bool check_rate_limit){
  check_interrupt_rate = check_rate_limit;

  for(uint16_t i=0U; i<NUM_INTERRUPTS; i++){
    interrupts[i].handler = &unused_interrupt_handler;
#ifndef BOOTSTUB
    interrupts[i].min_call_rate = 0U;
#endif
  }

  // Init interrupt timer for a 1s interval
  interrupt_timer_init();
}

#endif  // BOARD_DRIVERS_INTERRUPTS_H
