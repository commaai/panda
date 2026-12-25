#ifndef BOARD_DRIVERS_REGISTERS_H
#define BOARD_DRIVERS_REGISTERS_H

#include "board/drivers/drivers.h"

typedef struct {
  const volatile uint32_t *address;
  uint32_t value;
  uint32_t check_mask;
  bool logged_fault;
} reg;

// cppcheck-suppress misra-c2025-dir-4.9 ; as a function it changes the code that GCC generates for register_set()
#define CHECK_COLLISION(hash, addr) (((uint32_t) register_map[(hash)].address != 0U) && (register_map[(hash)].address != (addr)))

static reg register_map[REGISTER_MAP_SIZE] = {0};

// Hash spread in first and second iterations seems to be reasonable.
// See: tests/development/register_hashmap_spread.py
// Also, check the collision warnings in the debug output, and minimize those.
static uint16_t hash_addr(uint32_t input){
  return (uint16_t)(((input >> 16U) ^ ((((input + 1U) & 0xFFFFU) * HASHING_PRIME) & 0xFFFFU)) & (REGISTER_MAP_SIZE - 1U));
}

// Do not put bits in the check mask that get changed by the hardware
static void register_set(volatile uint32_t *addr, uint32_t val, uint32_t mask){
  ENTER_CRITICAL()
  // Set bits in register that are also in the mask
  (*addr) = ((*addr) & (~mask)) | (val & mask);

  // Add these values to the map
  uint16_t hash = hash_addr((uint32_t) addr);
  uint16_t tries = REGISTER_MAP_SIZE;
  while(CHECK_COLLISION(hash, addr) && (tries > 0U)) { hash = hash_addr((uint32_t) hash); tries--;}
  if (tries != 0U){
    register_map[hash].address = addr;
    register_map[hash].value = (register_map[hash].value & (~mask)) | (val & mask);
    register_map[hash].check_mask |= mask;
  } else {
    print("Hash collision: address 0x"); puth((uint32_t) addr); print("!\n");
  }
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

// To be called periodically
static inline void check_registers(void){
  // log again every 60 calls, a divergence at boot is printed before the device starts logging
  static uint8_t calls = 0U;
  calls = (uint8_t)((calls + 1U) % 60U);
  for(uint16_t i=0U; i<REGISTER_MAP_SIZE; i++){
    const volatile uint32_t *addr = register_map[i].address;
    if(addr != NULL){
      ENTER_CRITICAL()
      if((*addr & register_map[i].check_mask) != (register_map[i].value & register_map[i].check_mask)){
        if(!register_map[i].logged_fault || (calls == 0U)){
          print("Register 0x"); puth((uint32_t) addr); print(" divergent! Map: 0x"); puth(register_map[i].value); print(" Reg: 0x"); puth(*addr);
          print(" CR3: 0x"); puth(PWR->CR3); print("\n");
          register_map[i].logged_fault = true;
        }
        fault_occurred(FAULT_REGISTER_DIVERGENT);
      }
      EXIT_CRITICAL()
    }
  }
}

static void init_registers(void) {
  for(uint16_t i=0U; i<REGISTER_MAP_SIZE; i++){
    register_map[i].address = NULL;
    register_map[i].check_mask = 0U;
  }
}

#endif  // BOARD_DRIVERS_REGISTERS_H
