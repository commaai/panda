#ifndef BOARD_STM32H7_BOOTSTUB_DRIVERS_H
#define BOARD_STM32H7_BOOTSTUB_DRIVERS_H

#include "board/drivers/drivers.h"

// What the bootstub does in its own way: it logs nothing and doesn't check registers, interrupt enables or load

static void register_set(volatile uint32_t *addr, uint32_t val, uint32_t mask){
  ENTER_CRITICAL()
  (*addr) = ((*addr) & (~mask)) | (val & mask);
  // the peripheral gets a clock that this enables before the next access to it
  __DSB();
  EXIT_CRITICAL()
}

static void nvic_enable(IRQn_Type irq) {
  NVIC_EnableIRQ(irq);
}

static void nvic_disable(IRQn_Type irq) {
  NVIC_DisableIRQ(irq);
}

static void handle_interrupt(IRQn_Type irq_type) {
  call_interrupt_handler(irq_type);
}

static void interrupt_rates_tick(void) {
  for (uint16_t i = 0U; i < NUM_INTERRUPTS; i++) {
    interrupts[i].call_counter = 0U;
  }
}

static void assert_fatal(bool condition, const char *msg) {
  UNUSED(msg);
  while (!condition) {
    // hang
  }
}

#endif  // BOARD_STM32H7_BOOTSTUB_DRIVERS_H
