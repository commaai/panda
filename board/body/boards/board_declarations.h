#ifndef BOARD_BODY_BOARDS_BOARD_DECLARATIONS_H
#define BOARD_BODY_BOARDS_BOARD_DECLARATIONS_H

#include "stm32h7xx.h"

#include <stdint.h>
#include <stdbool.h>
#include "board/body/bldc/bldc_defs.h"

// ******************** Prototypes ********************
#ifndef BOOTSTUB
typedef void (*board_init)(void);
#endif

typedef struct {
  GPIO_TypeDef * const led_GPIO[3];
  const uint8_t led_pin[3];
#ifndef BOOTSTUB
  board_init init;
#endif
} board;

// ******************* Definitions ********************
#define HW_TYPE_BODY 0xB1U

#ifndef BOOTSTUB
// Pin definitions
// CAN
#define CAN_TX_PORT GPIOD
#define CAN_TX_PIN  1
#define CAN_RX_PORT GPIOD
#define CAN_RX_PIN  0
#define CAN_TRANSCEIVER_EN_PORT GPIOD
#define CAN_TRANSCEIVER_EN_PIN  12

// Ignition and charging detection
#define IGNITION_SW_PORT         GPIOC
#define IGNITION_SW_PIN          15
#define CHARGING_DETECT_PORT     GPIOC
#define CHARGING_DETECT_PIN      13

// Dotstar LED
#define DOTSTAR_CLK_PORT  GPIOB
#define DOTSTAR_CLK_PIN   3U
#define DOTSTAR_DATA_PORT GPIOB
#define DOTSTAR_DATA_PIN  5U

// Mici Power On
#define OBDC_POWER_ON_PORT GPIOB
#define OBDC_POWER_ON_PIN  12

// GPU Power On
#define GPU_POWER_ON_PORT GPIOD
#define GPU_POWER_ON_PIN  8

// Ignition On
#define OBDC_IGNITION_ON_PORT GPIOB
#define OBDC_IGNITION_ON_PIN  11
#endif

#endif  // BOARD_BODY_BOARDS_BOARD_DECLARATIONS_H
