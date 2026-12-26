#ifndef BOARD_DRIVERS_REGISTERS_H
#define BOARD_DRIVERS_REGISTERS_H

#include "board/drivers/drivers.h"

typedef struct {
  const volatile uint32_t *address;
  uint32_t value;
  uint32_t check_mask;
  bool logged_fault;
} reg;

static reg register_map[REGISTER_MAP_SIZE] = {0};

static bool register_collision(uint16_t hash, const volatile uint32_t *addr) {
  return (register_map[hash].address != NULL) && (register_map[hash].address != addr);
}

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
  uint16_t hash = hash_addr(address_of(addr));
  uint16_t tries = REGISTER_MAP_SIZE;
  while(register_collision(hash, addr) && (tries > 0U)) { hash = hash_addr((uint32_t) hash); tries--;}
  if (tries != 0U){
    register_map[hash].address = addr;
    register_map[hash].value = (register_map[hash].value & (~mask)) | (val & mask);
    register_map[hash].check_mask |= mask;
  } else {
#ifndef BOOTSTUB
    print("Hash collision: address 0x"); puth(address_of(addr)); print("!\n");
#endif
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

static void init_registers(void) {
  for(uint16_t i=0U; i<REGISTER_MAP_SIZE; i++){
    register_map[i].address = NULL;
    register_map[i].check_mask = 0U;
  }
}

#endif  // BOARD_DRIVERS_REGISTERS_H
