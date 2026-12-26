#ifndef BOARD_DRIVERS_GPIO_H
#define BOARD_DRIVERS_GPIO_H

#define MODE_OUTPUT 1
#define MODE_ALTERNATE 2
#define PULL_NONE 0
#if !defined(BOOTSTUB) || !defined(PANDA_BODY)
#define MODE_INPUT 0
#define PULL_UP 1
#endif
#ifdef PANDA_APP
#define MODE_ANALOG 3
#define PULL_DOWN 2
#endif

#define GPIO_PIN_COUNT 16U

static void set_gpio_mode(GPIO_TypeDef *GPIO, uint32_t pin, uint32_t mode) {
  if (pin < GPIO_PIN_COUNT) {
    ENTER_CRITICAL();
    uint32_t shift = pin * 2U;
    uint32_t tmp = GPIO->MODER;
    tmp &= ~(3UL << shift);
    tmp |= (mode << shift);
    register_set(&(GPIO->MODER), tmp, (3UL << shift));
    EXIT_CRITICAL();
  }
}

static void set_gpio_output(GPIO_TypeDef *GPIO, uint32_t pin, bool enabled) {
  ENTER_CRITICAL();
  if (enabled) {
    register_set_bits(&(GPIO->ODR), (1UL << pin));
  } else {
    register_clear_bits(&(GPIO->ODR), (1UL << pin));
  }
  set_gpio_mode(GPIO, pin, MODE_OUTPUT);
  EXIT_CRITICAL();
}

static void set_gpio_open_drain(GPIO_TypeDef *GPIO, uint32_t pin) {
  register_set_bits(&(GPIO->OTYPER), (1UL << pin));
}

static void set_gpio_alternate(GPIO_TypeDef *GPIO, uint32_t pin, uint32_t mode) {
  ENTER_CRITICAL();
  uint32_t tmp = GPIO->AFR[pin >> 3U];
  tmp &= ~(0xFUL << ((pin & 7U) * 4U));
  tmp |= mode << ((pin & 7U) * 4U);
  register_set(&(GPIO->AFR[pin >> 3]), tmp, (0xFUL << ((pin & 7U) * 4U)));
  set_gpio_mode(GPIO, pin, MODE_ALTERNATE);
  EXIT_CRITICAL();
}

static void set_gpio_pullup(GPIO_TypeDef *GPIO, uint32_t pin, uint32_t mode) {
  if (pin < GPIO_PIN_COUNT) {
    ENTER_CRITICAL();
    uint32_t shift = pin * 2U;
    uint32_t tmp = GPIO->PUPDR;
    tmp &= ~(3UL << shift);
    tmp |= (mode << shift);
    register_set(&(GPIO->PUPDR), tmp, (3UL << shift));
    EXIT_CRITICAL();
  }
}

#if !defined(BOOTSTUB) || !defined(PANDA_BODY)
static bool get_gpio_input(const GPIO_TypeDef *GPIO, uint32_t pin) {
  return (GPIO->IDR & (1UL << pin)) == (1UL << pin);
}
#endif

#ifndef PANDA_BODY
// Detection with internal pullup
#define PULL_EFFECTIVE_DELAY 4096U
static bool detect_with_pull(GPIO_TypeDef *GPIO, uint32_t pin, uint32_t mode) {
  set_gpio_mode(GPIO, pin, MODE_INPUT);
  set_gpio_pullup(GPIO, pin, mode);
  volatile uint32_t i = 0U;
  while (i < PULL_EFFECTIVE_DELAY) {
    i++;
  }
  bool ret = get_gpio_input(GPIO, pin);
  set_gpio_pullup(GPIO, pin, PULL_NONE);
  return ret;
}
#endif

#endif  // BOARD_DRIVERS_GPIO_H
