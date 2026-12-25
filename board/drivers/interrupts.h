#ifndef BOARD_DRIVERS_INTERRUPTS_H
#define BOARD_DRIVERS_INTERRUPTS_H

#include "board/drivers/drivers.h"

static void unused_interrupt_handler(void) {
  // Something is wrong if this handler is called!
  print("Unused interrupt handler called!\n");
  fault_occurred_value(FAULT_UNUSED_INTERRUPT_HANDLED, __get_IPSR());
}

static interrupt interrupts[NUM_INTERRUPTS] = {0};

// NVIC_SM_0: every IRQ enable goes through nvic_enable/nvic_disable, except the stop mode wakeups, which exit through a reset
static uint32_t nvic_expected[8] = {0};

static void nvic_enable(IRQn_Type irq) {
  ENTER_CRITICAL();
  nvic_expected[(uint32_t)irq >> 5U] |= (1UL << ((uint32_t)irq & 0x1FU));
  NVIC_EnableIRQ(irq);
  EXIT_CRITICAL();
}

static void nvic_disable(IRQn_Type irq) {
  ENTER_CRITICAL();
  nvic_expected[(uint32_t)irq >> 5U] &= ~(1UL << ((uint32_t)irq & 0x1FU));
  NVIC_DisableIRQ(irq);
  EXIT_CRITICAL();
}

// logs the first divergent IRQ, 0x100 added if it's the priority
static inline void nvic_check(void) {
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
    uint8_t priority = NVIC->IP[i];
    if ((diff == 0U) && (priority != 0U)) {
      first = 0x100U + (uint32_t)i;
    }
    diff |= priority;
  }
  if (diff != 0U) {
    fault_occurred_value(FAULT_REGISTER_DIVERGENT, first);
  }
}

static bool check_interrupt_rate = false;

#ifdef INTERRUPT_MONITORING
static uint32_t idle_time = 0U;
static uint32_t busy_time = 0U;
static uint8_t interrupt_load = 0U;  // 255 is all of the time
#endif

// every IRQ vector in board/stm32h7/startup_stm32h7x5xx.s points here
void handle_interrupt(void);
void handle_interrupt(void) {
  // exceptions 0 to 15 are the core's, IRQ n is exception 16 + n
  uint32_t irq_type = __get_IPSR() - 16U;
#ifdef INTERRUPT_MONITORING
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

  if (irq_type < NUM_INTERRUPTS) {
    interrupts[irq_type].call_counter++;
    interrupts[irq_type].handler();

    // Check that the interrupts don't fire too often
    if (check_interrupt_rate && (interrupts[irq_type].call_counter > interrupts[irq_type].max_call_rate)) {
      fault_occurred(interrupts[irq_type].call_rate_fault);
    }
  }

#ifdef INTERRUPT_MONITORING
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

#ifdef INTERRUPT_MONITORING
static uint32_t interrupt_timer_windows = 0U;
#endif

// Every second
static void interrupt_timer_handler(void) {
  static timer_check_t interrupt_timer_period = {0};
  if (INTERRUPT_TIMER->SR != 0U) {
    // cleared first, a flag cleared on the way out can retrigger the vector
    INTERRUPT_TIMER->SR = 0;
#ifdef INTERRUPT_MONITORING
    interrupt_timer_windows += 1U;
#endif
    uint32_t dt = 0U;
    if (timer_check(&interrupt_timer_period, &dt)) {
      fault_occurred_value(FAULT_TIMER, dt);
    }
    for (uint16_t i = 0U; i < NUM_INTERRUPTS; i++) {
      // Log IRQ call rate faults
      if (check_interrupt_rate && (interrupts[i].call_counter > interrupts[i].max_call_rate)) {
        print("Interrupt 0x"); puth(i); print(" fired too often (0x"); puth(interrupts[i].call_counter); print("/s)!\n");
      }

#ifdef INTERRUPT_MONITORING
      // the first window spans boot
      if (check_interrupt_rate && (interrupt_timer_windows > 1U) && (interrupts[i].call_counter < interrupts[i].min_call_rate)) {
        print("Interrupt 0x"); puth(i); print(" stopped firing (0x"); puth(interrupts[i].call_counter); print("/s)!\n");
        fault_occurred(FAULT_INTERRUPT_MISSING);
      }
#endif

      // Reset interrupt counters
      interrupts[i].call_rate = interrupts[i].call_counter;
      interrupts[i].call_counter = 0U;
    }

#ifdef INTERRUPT_MONITORING
    // Calculate interrupt load
    uint32_t total_time = busy_time + idle_time;
    interrupt_load = (total_time > 0U) ? (uint8_t)min_u32(((busy_time * 255U) + (total_time / 2U)) / total_time, 255U) : 0U;
    idle_time = 0U;
    busy_time = 0U;
#endif
  } else {
    // TIM6 shares the vector with the DAC, which has no interrupts enabled
    fault_occurred_value(FAULT_UNUSED_INTERRUPT_HANDLED, __get_IPSR());
  }
}

#ifdef INTERRUPT_MONITORING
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
  }

  // Init interrupt timer for a 1s interval
  interrupt_timer_init();
}

#endif  // BOARD_DRIVERS_INTERRUPTS_H
