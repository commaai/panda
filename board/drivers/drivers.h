#ifndef BOARD_DRIVERS_DRIVERS_H
#define BOARD_DRIVERS_DRIVERS_H

// The app and the bootstub are each one translation unit built from these header-only drivers, so the functions are static

#ifdef STM32H7
#ifndef BOOTSTUB
// ******************** fan ********************

struct fan_state_t {
  uint16_t tach_counter;
  uint16_t rpm;
  uint8_t power;
  uint8_t cooldown_counter;
};

static void llfan_init(void);

// ******************** harness ********************

#define HARNESS_STATUS_NC 0U
#define HARNESS_STATUS_NORMAL 1U
#define HARNESS_STATUS_FLIPPED 2U

struct harness_t {
  uint8_t status;
  uint16_t sbu1_voltage_mV;
  uint16_t sbu2_voltage_mV;
  bool relay_driven;
  bool sbu_adc_lock;
};

typedef struct {
  GPIO_TypeDef * const GPIO_SBU1;
  GPIO_TypeDef * const GPIO_SBU2;
  GPIO_TypeDef * const GPIO_relay_SBU1;
  GPIO_TypeDef * const GPIO_relay_SBU2;
  const uint8_t pin_SBU1;
  const uint8_t pin_SBU2;
  const uint8_t pin_relay_SBU1;
  const uint8_t pin_relay_SBU2;
  const adc_signal_t adc_signal_SBU1;
  const adc_signal_t adc_signal_SBU2;
} harness_configuration;

// ******************** simple_watchdog ********************

typedef struct {
  uint32_t fault;
  uint32_t last_ts;
  uint32_t threshold;
} simple_watchdog_state_t;

// ******************** timers ********************

uint32_t microsecond_timer_get(void);  // opendbc's safety code calls it too
#endif

// ******************** interrupts ********************

typedef struct {
  void (*handler)(void);
  uint32_t call_counter;
  uint32_t call_rate;       // only in the panda app, for the host
  uint32_t max_call_rate;   // Call rate is defined as the amount of calls each second
  uint32_t min_call_rate;   // only in the panda app
  uint32_t call_rate_fault;
} interrupt;

typedef struct {
  uint32_t last_ts;
  uint32_t prev_ts;
  uint32_t mismatches;
} timer_check_t;
static void handle_interrupt(IRQn_Type irq_type);
static void interrupt_rates_tick(void);
static void nvic_enable(IRQn_Type irq);
static bool timer_check(timer_check_t *check, uint32_t *dt_out);
static void interrupt_timer_init(void);

#define REGISTER_INTERRUPT(irq_num, func_ptr, call_rate_max, rate_fault) \
  interrupts[irq_num].handler = (func_ptr);  \
  interrupts[irq_num].call_counter = 0U;   \
  interrupts[irq_num].max_call_rate = (call_rate_max); \
  interrupts[irq_num].call_rate_fault = (rate_fault);

// ******************** registers ********************

static void register_set(volatile uint32_t *addr, uint32_t val, uint32_t mask);

#endif // STM32H7

// ******************** debug ********************
#ifndef BOOTSTUB
static void print(const char *a);
static void puth(uint32_t i);
static void putd(uint32_t i);
#endif

#endif  // BOARD_DRIVERS_DRIVERS_H
