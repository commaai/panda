#ifndef BOARD_DRIVERS_CHECK_REGISTERS_H
#define BOARD_DRIVERS_CHECK_REGISTERS_H

#include "board/drivers/address_registers.h"
#include "board/drivers/registers.h"

static void register_log_divergent(uint32_t addr, uint32_t expected, uint32_t value) {
  print("Register 0x"); puth(addr); print(" divergent! Map: 0x"); puth(expected); print(" Reg: 0x"); puth(value);
  print(" CR3: 0x"); puth(PWR->CR3); print("\n");
}

// To be called periodically
static void check_registers(void){
  // log again every 60 calls, a divergence at boot is printed before the device starts logging
  static uint8_t calls = 0U;
  calls = (uint8_t)((calls + 1U) % 60U);
  for(uint16_t i=0U; i<REGISTER_MAP_SIZE; i++){
    const volatile uint32_t *addr = register_map[i].address;
    if(addr != NULL){
      ENTER_CRITICAL()
      if((*addr & register_map[i].check_mask) != (register_map[i].value & register_map[i].check_mask)){
        if(!register_map[i].logged_fault || (calls == 0U)){
          uint32_t value = *addr;
          register_log_divergent(address_of(addr), register_map[i].value, value);
          register_map[i].logged_fault = true;
        }
        fault_occurred(FAULT_REGISTER_DIVERGENT);
      }
      EXIT_CRITICAL()
    }
  }
  for (uint8_t i = 0U; i < ADDRESS_REGISTER_MAP_SIZE; i++) {
    const address_register *addr = address_register_map[i].address;
    if (addr != NULL) {
      ENTER_CRITICAL()
      if (*addr != address_register_map[i].value) {
        if (!address_register_map[i].logged_fault || (calls == 0U)) {
          const volatile void *current = *addr;
          uint32_t expected = address_of(address_register_map[i].value);
          uint32_t value = address_of(current);
          register_log_divergent(address_of(addr), expected, value);
          address_register_map[i].logged_fault = true;
        }
        fault_occurred(FAULT_REGISTER_DIVERGENT);
      }
      EXIT_CRITICAL()
    }
  }
}

#endif  // BOARD_DRIVERS_CHECK_REGISTERS_H
