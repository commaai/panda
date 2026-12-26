#ifndef BOARD_DRIVERS_DRIVERS_H
#define BOARD_DRIVERS_DRIVERS_H

// The firmware, the bootstub and the body are each one translation unit built
// from these header-only drivers, so the driver functions are static. The ones
// that not all three of them call are static inline, so GCC doesn't warn that
// they're unused.

#ifdef STM32H7
// ******************** interrupts ********************

typedef struct {
  void (*handler)(void);
  uint32_t call_counter;
  uint32_t call_rate;
  uint32_t max_call_rate;   // Call rate is defined as the amount of calls each second
  uint32_t min_call_rate;
  uint32_t call_rate_fault;
} interrupt;

typedef struct {
  uint32_t last_ts;
  uint32_t prev_ts;
  uint32_t mismatches;
} timer_check_t;
static bool timer_check(timer_check_t *check, uint32_t *dt_out);
static void interrupt_timer_init(void);
uint32_t microsecond_timer_get(void);

#define REGISTER_INTERRUPT(irq_num, func_ptr, call_rate_max, rate_fault) \
  interrupts[(irq_num)].handler = (func_ptr);  \
  interrupts[(irq_num)].call_counter = 0U;   \
  interrupts[(irq_num)].call_rate = 0U;   \
  interrupts[(irq_num)].max_call_rate = (call_rate_max); \
  interrupts[(irq_num)].call_rate_fault = (rate_fault);

#endif // STM32H7

// ******************** registers ********************

// 10 bit hash with 23 as a prime
#define REGISTER_MAP_SIZE 0x400U
#define HASHING_PRIME 23U

// the DMA address registers, 18 in the panda app
#define ADDRESS_REGISTER_MAP_SIZE 24U

// ******************** debug ********************
#ifndef BOOTSTUB
static void print(const char *a);
static void puth(uint32_t i);
#endif

#endif  // BOARD_DRIVERS_DRIVERS_H
