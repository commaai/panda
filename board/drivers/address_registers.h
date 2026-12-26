#ifndef BOARD_DRIVERS_ADDRESS_REGISTERS_H
#define BOARD_DRIVERS_ADDRESS_REGISTERS_H

#include "board/drivers/drivers.h"

// 18 in the panda app
#define ADDRESS_REGISTER_MAP_SIZE 24U

typedef struct {
  const address_register *address;
  const volatile void *value;
  bool logged_fault;
} address_reg;

static address_reg address_register_map[ADDRESS_REGISTER_MAP_SIZE] = {0};

// Set a register that holds the address of a buffer or another register. There are few, so they're in a list
static void register_set_address(address_register *addr, const volatile void *val) {
  ENTER_CRITICAL()
  (void)*addr;
  *addr = val;

  uint8_t i = 0U;
  while ((i < ADDRESS_REGISTER_MAP_SIZE) && (address_register_map[i].address != NULL) && (address_register_map[i].address != addr)) {
    i++;
  }
  if (i < ADDRESS_REGISTER_MAP_SIZE) {
    address_register_map[i].address = addr;
    address_register_map[i].value = val;
  } else {
#ifndef BOOTSTUB
    print("Address register map full: address 0x"); puth(address_of(addr)); print("!\n");
#endif
  }
  EXIT_CRITICAL()
}

#endif  // BOARD_DRIVERS_ADDRESS_REGISTERS_H
