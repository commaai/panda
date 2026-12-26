  .syntax unified
  .cpu cortex-m7
  .thumb

  .section .text.address_of
  .global address_of
  .type address_of, %function

/* uint32_t address_of(const volatile void *object): the address as a number, which is what the pointer is in r0 */
address_of:
  bx lr
  .size address_of, .-address_of
