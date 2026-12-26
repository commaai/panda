#ifndef BOARD_STM32H7_ASSEMBLY_H
#define BOARD_STM32H7_ASSEMBLY_H

// Functions in assembly, for what C has no way to say. None of them calls anything, see tests/misra/external_leaf.txt.
// Each image only links those that it calls

// cpu.s
void enable_fpu(void);
void wait_for_interrupt(void);

// jump_to_image.s
void jump_to_image(const uint32_t vectors[]);

// startup_stm32h7x5xx.s
void raise_hardfault(void);

// fault_inject.s
void inject_stack_overflow(void);

#endif  // BOARD_STM32H7_ASSEMBLY_H
