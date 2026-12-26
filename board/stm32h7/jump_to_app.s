/* Only linked into the bootstub, which calls this once it verified the app */

  .syntax unified
  .cpu cortex-m7
  .thumb

/* the second word of the app's vector table is its reset handler, which sets the stack pointer itself */
  .section  .text.jump_to_app,"ax",%progbits
  .global  jump_to_app
  .type  jump_to_app, %function
jump_to_app:
  ldr   r3, =app_start
  ldr   r3, [r3, #4]
  bx    r3
  .size  jump_to_app, .-jump_to_app
  .pool
