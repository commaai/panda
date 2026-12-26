#ifndef BOARD_SYS_SYS_H
#define BOARD_SYS_SYS_H

// ******************** critical ********************

#ifndef ENTER_CRITICAL
#define ENTER_CRITICAL()                                      \
  __disable_irq();                                            \
  global_critical_depth += 1U;
#endif

#ifndef EXIT_CRITICAL
#define EXIT_CRITICAL()                                       \
  global_critical_depth -= 1U;                                \
  if (interrupts_enabled && (global_critical_depth == 0U)) {  \
    __enable_irq();                                           \
  }
#endif

// ******************** faults ********************

// Fault types, matches cereal.log.PandaState.FaultType
#define FAULT_UNUSED_INTERRUPT_HANDLED      (1UL << 1)
#define FAULT_INTERRUPT_RATE_INTERRUPTS     (1UL << 7)
#define FAULT_INTERRUPT_RATE_USB            (1UL << 15)
#define FAULT_CLOCK                         (1UL << 16)
#define FAULT_INTERRUPT_MISSING             (1UL << 17)
#define FAULT_REGISTER_DIVERGENT            (1UL << 18)
#define FAULT_TIMER                         (1UL << 29)

#if !defined(BOOTSTUB) || !defined(PANDA_BODY)
#define FAULT_ADC                           (1UL << 24)
#endif

#ifndef BOOTSTUB
#define FAULT_INTERRUPT_RATE_CAN_1          (1UL << 2)
#define FAULT_INTERRUPT_RATE_CAN_2          (1UL << 3)
#define FAULT_INTERRUPT_RATE_CAN_3          (1UL << 4)
#define FAULT_INTERRUPT_RATE_TICK           (1UL << 21)
#define FAULT_MPU                           (1UL << 28)
#endif

#ifndef PANDA_BODY
#define FAULT_DMA                           (1UL << 14)
#define FAULT_INTERRUPT_RATE_SPI            (1UL << 23)
#define FAULT_SIREN_MALFUNCTION             (1UL << 25)
#define FAULT_INTERRUPT_RATE_SOUND_DMA      (1UL << 27)
#endif

#if !defined(BOOTSTUB) && !defined(PANDA_BODY)
#define FAULT_RELAY_MALFUNCTION             (1UL << 0)
#define FAULT_INTERRUPT_RATE_TACH           (1UL << 5)
#define FAULT_SELF_TEST_CPU                 (1UL << 9)
#define FAULT_SELF_TEST_RAM                 (1UL << 10)
#define FAULT_SELF_TEST_FLASH               (1UL << 11)
#define FAULT_ECC                           (1UL << 12)
#define FAULT_OUTPUT_READBACK               (1UL << 13)
#define FAULT_HEARTBEAT_LOOP_WATCHDOG       (1UL << 26)
#define FAULT_SAFETY_REDUNDANCY             (1UL << 30)
#endif

#if !defined(BOOTSTUB) && defined(PANDA_BODY)
#define FAULT_INTERRUPT_RATE_EXTI           (1UL << 22)
#endif

#ifndef BOOTSTUB
// permanent faults put panda in the safe state until reset
// TODO: enable faults one by one once their fleet rate is checked
#define PERMANENT_FAULTS 0U
#endif

#endif  // BOARD_SYS_SYS_H
