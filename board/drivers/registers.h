#ifndef BOARD_DRIVERS_REGISTERS_H
#define BOARD_DRIVERS_REGISTERS_H

#include "board/drivers/drivers.h"
#ifdef PANDA_APP
#include "board/drivers/register_map.h"
#endif

// The panda app keeps what these set, and check_registers() compares the registers with it

// Do not put bits in the check mask that get changed by the hardware
static void register_set(volatile uint32_t *addr, uint32_t val, uint32_t mask){
  ENTER_CRITICAL()
  // Set bits in register that are also in the mask
  (*addr) = ((*addr) & (~mask)) | (val & mask);
#ifdef PANDA_APP
  register_map_add(addr, val, mask);
#else
  // the peripheral gets a clock that this enables before the next access to it
  __DSB();
#endif
  EXIT_CRITICAL()
}

// Set individual bits. Also add them to the check_mask.
// Do not use this to change bits that get reset by the hardware
static void register_set_bits(volatile uint32_t *addr, uint32_t val) {
  register_set(addr, val, val);
}

// Clear individual bits. Also add them to the check_mask.
// Do not use this to clear bits that get set by the hardware
static void register_clear_bits(volatile uint32_t *addr, uint32_t val) {
  register_set(addr, (~val), val);
}

// the body has no DMA
#ifndef PANDA_BODY
// Set a register that holds the address of what a DMA reads, or of another register
static void register_set_address(address_register *addr, const volatile void *val) {
  ENTER_CRITICAL()
  (void)*addr;
  *addr = val;
#ifdef PANDA_APP
  address_register_map_add(addr, NULL, val);
#endif
  EXIT_CRITICAL()
}

// Set a register that holds the address of a buffer that a DMA writes
static void register_set_buffer(buffer_register *addr, volatile void *val) {
  ENTER_CRITICAL()
  (void)*addr;
  *addr = val;
#ifdef PANDA_APP
  address_register_map_add(NULL, addr, val);
#endif
  EXIT_CRITICAL()
}
#endif  // PANDA_BODY

#endif  // BOARD_DRIVERS_REGISTERS_H
