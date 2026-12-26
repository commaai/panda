#ifndef BOARD_STM32H7_LLFDCAN_DECLARATIONS_H
#define BOARD_STM32H7_LLFDCAN_DECLARATIONS_H

#include "board/can.h"

// SAE J2284-4 document specifies a bus-line network running at 2 Mbit/s
// SAE J2284-5 document specifies a point-to-point communication running at 5 Mbit/s

#define CAN_PCLK 80000U // KHz, sourced from PLL1Q
#define BITRATE_PRESCALER 2U // Valid from 250Kbps to 5Mbps with 80Mhz clock
#define CAN_SP_NOMINAL 80U // 80% for both SAE J2284-4 and SAE J2284-5
#define CAN_SP_DATA_2M 80U // 80% for SAE J2284-4
#define CAN_SP_DATA_5M 75U // 75% for SAE J2284-5

// FDCAN core settings
#define FDCAN_OFFSET 3384UL // bytes for each FDCAN module, equally
#define FDCAN_OFFSET_W 846UL // words for each FDCAN module, equally

// FDCAN_RX_FIFO_0_EL_CNT + FDCAN_TX_FIFO_EL_CNT can't exceed 47 elements (47 * 72 bytes = 3,384 bytes) per FDCAN module

// RX FIFO 0
#define FDCAN_RX_FIFO_0_EL_CNT 46UL
#define FDCAN_RX_FIFO_0_EL_W_SIZE 18UL // words: 2 of header, 16 of data

// TX FIFO
#define FDCAN_TX_FIFO_EL_CNT 1UL
#define FDCAN_TX_FIFO_OFFSET (FDCAN_RX_FIFO_0_EL_CNT * FDCAN_RX_FIFO_0_EL_W_SIZE)

#define CAN_ACK_ERROR 3U

typedef struct {
  volatile uint32_t header[2];
  volatile uint32_t data_word[CANPACKET_DATA_SIZE_MAX/4U];
} canfd_fifo;

// message RAM of one FDCAN module
typedef struct {
  canfd_fifo rx_fifo_0[FDCAN_RX_FIFO_0_EL_CNT];
  canfd_fifo tx_fifo[FDCAN_TX_FIFO_EL_CNT];
} fdcan_message_ram;
_Static_assert(sizeof(fdcan_message_ram) == FDCAN_OFFSET, "the message RAM of a module must be full, and end where the next one starts");

// at its address by the linker script
extern fdcan_message_ram fdcan_ram[PANDA_CAN_CNT];

static bool llcan_init(FDCAN_GlobalTypeDef *FDCANx);

#endif  // BOARD_STM32H7_LLFDCAN_DECLARATIONS_H
