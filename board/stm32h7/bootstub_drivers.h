#ifndef BOARD_STM32H7_BOOTSTUB_DRIVERS_H
#define BOARD_STM32H7_BOOTSTUB_DRIVERS_H

#include "board/drivers/drivers.h"

// What the bootstub has in place of registers.h and interrupts.h: nothing is logged or checked periodically

// ******************** registers ********************

static void register_set(volatile uint32_t *addr, uint32_t val, uint32_t mask){
  ENTER_CRITICAL()
  (*addr) = ((*addr) & (~mask)) | (val & mask);
  // the peripheral gets a clock that this enables before the next access to it
  __DSB();
  EXIT_CRITICAL()
}

static void register_set_bits(volatile uint32_t *addr, uint32_t val) {
  register_set(addr, val, val);
}

static void register_clear_bits(volatile uint32_t *addr, uint32_t val) {
  register_set(addr, (~val), val);
}

static void register_set_address(address_register *addr, const volatile void *val) {
  ENTER_CRITICAL()
  (void)*addr;
  *addr = val;
  EXIT_CRITICAL()
}

static void register_set_buffer(buffer_register *addr, volatile void *val) {
  ENTER_CRITICAL()
  (void)*addr;
  *addr = val;
  EXIT_CRITICAL()
}

// ******************** interrupts ********************

static interrupt interrupts[NUM_INTERRUPTS] = {0};

static bool check_interrupt_rate = false;

static void unused_interrupt_handler(void) {
  fault_occurred_value(FAULT_UNUSED_INTERRUPT_HANDLED, __get_IPSR());
}

static void nvic_enable(IRQn_Type irq) {
  ENTER_CRITICAL();
  NVIC_EnableIRQ(irq);
  EXIT_CRITICAL();
}

static void nvic_disable(IRQn_Type irq) {
  ENTER_CRITICAL();
  NVIC_DisableIRQ(irq);
  EXIT_CRITICAL();
}

static void handle_interrupt(IRQn_Type irq_type){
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
}

static uint32_t microsecond_timer_get(void) {
  return MICROSECOND_TIMER->CNT;
}

// Every second
static void interrupt_timer_handler(void) {
  static timer_check_t interrupt_timer_period = {0};
  if (INTERRUPT_TIMER->SR != 0U) {
    // cleared first, a flag cleared on the way out can retrigger the vector
    INTERRUPT_TIMER->SR = 0;
    uint32_t dt = 0U;
    if (timer_check(&interrupt_timer_period, &dt)) {
      fault_occurred_value(FAULT_TIMER, dt);
    }
    for (uint16_t i = 0U; i < NUM_INTERRUPTS; i++) {
      interrupts[i].call_counter = 0U;
    }
  } else {
    // TIM6 shares the vector with the DAC, which has no interrupts enabled
    fault_occurred_value(FAULT_UNUSED_INTERRUPT_HANDLED, __get_IPSR());
  }
}

static void init_interrupts(bool check_rate_limit){
  check_interrupt_rate = check_rate_limit;

  for(uint16_t i=0U; i<NUM_INTERRUPTS; i++){
    interrupts[i].handler = &unused_interrupt_handler;
  }

  // Init interrupt timer for a 1s interval
  interrupt_timer_init();
}

// ******************** assert ********************

static void assert_fatal(bool condition, const char *msg) {
  UNUSED(msg);
  while (!condition) {
    // hang
  }
}

#endif  // BOARD_STM32H7_BOOTSTUB_DRIVERS_H
