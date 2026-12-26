/* What the core does with one instruction or register that C has no way to say. See board/stm32h7/cpu.h */

  .syntax unified
  .cpu cortex-m7
  .thumb

/* a call, so nothing uses the FPU before it's enabled */
  .section  .text.enable_fpu,"ax",%progbits
  .global  enable_fpu
  .type  enable_fpu, %function
enable_fpu:
  ldr   r2, =0xE000ED88     /* SCB->CPACR */
  ldr   r3, [r2]
  orr   r3, r3, #0xF00000   /* full access to CP10 and CP11 */
  str   r3, [r2]
  bx    lr
  .size  enable_fpu, .-enable_fpu
  .pool

/* sleeps until the next interrupt, in stop mode if SLEEPDEEP is set */
  .section  .text.wait_for_interrupt,"ax",%progbits
  .global  wait_for_interrupt
  .type  wait_for_interrupt, %function
wait_for_interrupt:
  wfi
  bx    lr
  .size  wait_for_interrupt, .-wait_for_interrupt
