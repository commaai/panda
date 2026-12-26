#ifndef BOARD_STM32H7_ASSEMBLY_APP_H
#define BOARD_STM32H7_ASSEMBLY_APP_H

// Functions in assembly that only the app links, see assembly.h

// cpu.s
void enable_fpu(void);
void wait_for_interrupt(void);

// fault_inject.s
void inject_stack_overflow(void);

#endif  // BOARD_STM32H7_ASSEMBLY_APP_H
