/* Leaves for the image with this vector table, the app or the ROM bootloader */

  .syntax unified
  .cpu cortex-m7
  .thumb

/* void jump_to_image(const uint32_t vectors[]): the second word is its reset handler, which sets the stack pointer itself */
  .section  .text.jump_to_image,"ax",%progbits
  .global  jump_to_image
  .type  jump_to_image, %function
jump_to_image:
  ldr   r3, [r0, #4]
  bx    r3
  .size  jump_to_image, .-jump_to_image
