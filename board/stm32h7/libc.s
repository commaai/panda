/*
  memcpy and memset. GCC calls them for struct copies and initializers, even with -fno-builtin, so they must exist.
  C can't define them without declaring reserved names, and the toolchain that CI installs has no libc.a to link.
  <string.h> declares them.
*/

  .syntax unified
  .cpu cortex-m7
  .thumb

/* void *memcpy(void *dest, const void *src, size_t len): words if both are aligned, then the rest in bytes */
  .section  .text.memcpy,"ax",%progbits
  .balign 32
  .global  memcpy
  .type  memcpy, %function
memcpy:
  mov   ip, r0              /* r0 is also the return value */
  orr   r3, r0, r1
  lsls  r3, r3, #30
  bne   3f
  push  {r4, r5, r6, lr}
  b     2f
1:                          /* 16 bytes at a time */
  ldr   r3, [r1], #4
  ldr   r4, [r1], #4
  ldr   r5, [r1], #4
  ldr   r6, [r1], #4
  str   r3, [ip], #4
  str   r4, [ip], #4
  str   r5, [ip], #4
  str   r6, [ip], #4
2:
  subs  r2, r2, #16
  bhs   1b
  adds  r2, r2, #16
  pop   {r4, r5, r6, lr}
  b     5f
4:                          /* one word */
  ldr   r3, [r1], #4
  str   r3, [ip], #4
5:
  subs  r2, r2, #4
  bhs   4b
  adds  r2, r2, #4
3:
  cbz   r2, 7f
6:                          /* one byte */
  ldrb  r3, [r1], #1
  strb  r3, [ip], #1
  subs  r2, r2, #1
  bne   6b
7:
  bx    lr
  .size  memcpy, .-memcpy

/* void *memset(void *str, int c, size_t n). zeroes every CAN packet from the host, so the loop is in one flash line */
  .section  .text.memset,"ax",%progbits
  .balign 32
  .global  memset
  .type  memset, %function
memset:
  adds  r2, r2, r0
  mov   r3, r0
  b     2f
1:
  strb  r1, [r3], #1
2:
  cmp   r3, r2
  bne   1b
  bx    lr
  .size  memset, .-memset

/* void delay(uint32_t a): a * 13 / 5 rounds of a busy loop. The timing is that of these instructions in one flash line,
   the loop is 2.6x faster when 32-byte aligned (ART accelerator prefetches flash in 32-byte chunks) */
  .section  .text.delay,"ax",%progbits
  .balign 32
  .global  delay
  .type  delay, %function
delay:
  movs  r3, #13
  sub   sp, #8
  muls  r0, r3, r0
  movs  r3, #5
  udiv  r0, r0, r3
  movs  r3, #0
1:
  str   r3, [sp, #4]
  ldr   r3, [sp, #4]
  cmp   r3, r0
  bcc   2f
  add   sp, #8
  bx    lr
2:
  ldr   r3, [sp, #4]
  adds  r3, r3, #1
  b     1b
  .size  delay, .-delay
