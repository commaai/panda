#ifndef BOARD_DRIVERS_REGISTERS_H
#define BOARD_DRIVERS_REGISTERS_H

#include "board/drivers/drivers.h"

#ifndef BOOTSTUB
// 10 bit hash with 23 as a prime
#define REGISTER_MAP_SIZE 0x400U
#define HASHING_PRIME 23U

typedef struct {
  const volatile uint32_t *address;
  uint32_t value;
  uint32_t check_mask;
  bool logged_fault;
} reg;

static reg register_map[REGISTER_MAP_SIZE] = {0};

// The registers that hold an address. There are few, 18 so far, so they're in a list
#define ADDRESS_REGISTER_MAP_SIZE 24U

typedef struct {
  // one of the two is NULL
  const address_register *address;
  const buffer_register *buffer;
  const volatile void *value;
  bool logged_fault;
} address_reg;

static address_reg address_register_map[ADDRESS_REGISTER_MAP_SIZE] = {0};

static bool register_collision(uint16_t hash, const volatile uint32_t *addr) {
  return (register_map[hash].address != NULL) && (register_map[hash].address != addr);
}

// Hash spread in first and second iterations seems to be reasonable.
// See: tests/development/register_hashmap_spread.py
// Also, check the collision warnings in the debug output, and minimize those.
static uint16_t hash_addr(uint32_t input){
  return (uint16_t)(((input >> 16U) ^ ((((input + 1U) & 0xFFFFU) * HASHING_PRIME) & 0xFFFFU)) & (REGISTER_MAP_SIZE - 1U));
}

static void address_register_map_add(const address_register *address, const buffer_register *buffer, const volatile void *val) {
  uint8_t i = 0U;
  while ((i < ADDRESS_REGISTER_MAP_SIZE) && (address_register_map[i].value != NULL) &&
         ((address_register_map[i].address != address) || (address_register_map[i].buffer != buffer))) {
    i++;
  }
  if (i < ADDRESS_REGISTER_MAP_SIZE) {
    address_register_map[i].address = address;
    address_register_map[i].buffer = buffer;
    address_register_map[i].value = val;
  } else {
    print("Address register map full\n");
  }
}
#endif  // BOOTSTUB

// Do not put bits in the check mask that get changed by the hardware
static void register_set(volatile uint32_t *addr, uint32_t val, uint32_t mask){
  ENTER_CRITICAL()
  // Set bits in register that are also in the mask
  (*addr) = ((*addr) & (~mask)) | (val & mask);

#ifdef BOOTSTUB
  // the peripheral gets a clock that this enables before the next access to it
  __DSB();
#else
  // Add these values to the map
  uint16_t hash = hash_addr(address_of(addr));
  uint16_t tries = REGISTER_MAP_SIZE;
  while(register_collision(hash, addr) && (tries > 0U)) { hash = hash_addr((uint32_t) hash); tries--;}
  if (tries != 0U){
    register_map[hash].address = addr;
    register_map[hash].value = (register_map[hash].value & (~mask)) | (val & mask);
    register_map[hash].check_mask |= mask;
  } else {
    print("Hash collision: address 0x"); puth(address_of(addr)); print("!\n");
  }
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

// Set a register that holds the address of what a DMA reads, or of another register
static void register_set_address(address_register *addr, const volatile void *val) {
  ENTER_CRITICAL()
  (void)*addr;
  *addr = val;
#ifndef BOOTSTUB
  address_register_map_add(addr, NULL, val);
#endif
  EXIT_CRITICAL()
}

// Set a register that holds the address of a buffer that a DMA writes
static void register_set_buffer(buffer_register *addr, volatile void *val) {
  ENTER_CRITICAL()
  (void)*addr;
  *addr = val;
#ifndef BOOTSTUB
  address_register_map_add(NULL, addr, val);
#endif
  EXIT_CRITICAL()
}

#ifndef BOOTSTUB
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
    const address_register *address = address_register_map[i].address;
    const buffer_register *buffer = address_register_map[i].buffer;
    const volatile void *current = NULL;
    uint32_t addr = 0U;
    ENTER_CRITICAL()
    if (address != NULL) {
      current = *address;
      addr = address_of(address);
    }
    if (buffer != NULL) {
      current = *buffer;
      addr = address_of(buffer);
    }
    // an entry that isn't used has NULL in both
    if (current != address_register_map[i].value) {
      if (!address_register_map[i].logged_fault || (calls == 0U)) {
        uint32_t expected = address_of(address_register_map[i].value);
        uint32_t value = address_of(current);
        register_log_divergent(addr, expected, value);
        address_register_map[i].logged_fault = true;
      }
      fault_occurred(FAULT_REGISTER_DIVERGENT);
    }
    EXIT_CRITICAL()
  }
}

static void init_registers(void) {
  for(uint16_t i=0U; i<REGISTER_MAP_SIZE; i++){
    register_map[i].address = NULL;
    register_map[i].check_mask = 0U;
  }
}
#endif  // BOOTSTUB

#endif  // BOARD_DRIVERS_REGISTERS_H
