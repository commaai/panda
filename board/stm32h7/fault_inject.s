/* Faults that C can't cause on purpose, for testing. Only linked into the app of an ALLOW_DEBUG build */

  .syntax unified
  .cpu cortex-m7
  .thumb

/* an undefined instruction, a HardFault */
  .section  .text.inject_hardfault,"ax",%progbits
  .global  inject_hardfault
  .type  inject_hardfault, %function
inject_hardfault:
  udf   #255
  .size  inject_hardfault, .-inject_hardfault

/* runs the stack into its MPU guard */
  .section  .text.inject_stack_overflow,"ax",%progbits
  .global  inject_stack_overflow
  .type  inject_stack_overflow, %function
inject_stack_overflow:
  ldr   r0, =stack_guard + 32
  msr   msp, r0
  push  {r0-r3}
  bx    lr
  .size  inject_stack_overflow, .-inject_stack_overflow
  .pool
