#ifndef BOARD_DRIVERS_FDCAN_H
#define BOARD_DRIVERS_FDCAN_H

#include "board/bytes.h"
#include "board/drivers/drivers.h"

static FDCAN_GlobalTypeDef *canif_from_can_num(uint32_t can_number) {
  static FDCAN_GlobalTypeDef *const cans[PANDA_CAN_CNT] = {FDCAN1, FDCAN2, FDCAN3};
  return cans[can_number];
}

static bool can_set_speed(uint8_t can_number) {
  FDCAN_GlobalTypeDef *FDCANx = canif_from_can_num(can_number);
  uint8_t bus_number = bus_num_from_can_num(can_number);

  return llcan_set_speed(
    FDCANx,
    bus_config[bus_number].can_speed,
    bus_config[bus_number].can_data_speed,
    bus_config[bus_number].canfd_non_iso,
    can_mode.loopback,
    can_mode.silent
  );
}

static void can_clear_send(FDCAN_GlobalTypeDef *FDCANx, uint8_t can_number) {
  static uint32_t last_reset = 0U;
  uint32_t time = microsecond_timer_get();

  // Resetting CAN core is a slow blocking operation, limit frequency
  if (get_ts_elapsed(time, last_reset) > 100000U) {  // 10 Hz
    uint32_t tx_free = FDCANx->TXFQS & FDCAN_TXFQS_TFFL;
#ifndef PANDA_BODY
    can_health[can_number].can_core_reset_cnt += 1U;
    can_health[can_number].total_tx_lost_cnt += (FDCAN_TX_FIFO_EL_CNT - tx_free); // TX FIFO msgs will be lost after reset
#else
    UNUSED(can_number);
    UNUSED(tx_free);
#endif
    llcan_clear_send(FDCANx);
    last_reset = time;
  }
}

static void update_can_health_pkt(uint8_t can_number, uint32_t ir_reg) {
  FDCAN_GlobalTypeDef *FDCANx = canif_from_can_num(can_number);
  uint32_t psr_reg = FDCANx->PSR;
  uint32_t ecr_reg = FDCANx->ECR;

  uint8_t last_error = (uint8_t)((psr_reg & FDCAN_PSR_LEC) >> FDCAN_PSR_LEC_Pos);
  uint8_t last_data_error = (uint8_t)((psr_reg & FDCAN_PSR_DLEC) >> FDCAN_PSR_DLEC_Pos);
  can_health[can_number].transmit_error_cnt = (uint8_t)((ecr_reg & FDCAN_ECR_TEC) >> FDCAN_ECR_TEC_Pos);

#ifndef PANDA_BODY
  static const IRQn_Type can_irq_number[PANDA_CAN_CNT][2] = {
    { FDCAN1_IT0_IRQn, FDCAN1_IT1_IRQn },
    { FDCAN2_IT0_IRQn, FDCAN2_IT1_IRQn },
    { FDCAN3_IT0_IRQn, FDCAN3_IT1_IRQn },
  };

  can_health[can_number].bus_off = (uint8_t)((psr_reg & FDCAN_PSR_BO) >> FDCAN_PSR_BO_Pos);
  can_health[can_number].bus_off_cnt += can_health[can_number].bus_off;
  can_health[can_number].error_warning = (uint8_t)((psr_reg & FDCAN_PSR_EW) >> FDCAN_PSR_EW_Pos);
  can_health[can_number].error_passive = (uint8_t)((psr_reg & FDCAN_PSR_EP) >> FDCAN_PSR_EP_Pos);

  can_health[can_number].last_error = last_error;
  if ((can_health[can_number].last_error != 0U) && (can_health[can_number].last_error != 7U)) {
    can_health[can_number].last_stored_error = can_health[can_number].last_error;
  }

  can_health[can_number].last_data_error = last_data_error;
  if ((can_health[can_number].last_data_error != 0U) && (can_health[can_number].last_data_error != 7U)) {
    can_health[can_number].last_data_stored_error = can_health[can_number].last_data_error;
  }

  can_health[can_number].receive_error_cnt = (uint8_t)((ecr_reg & FDCAN_ECR_REC) >> FDCAN_ECR_REC_Pos);

  can_health[can_number].irq0_call_rate = interrupts[can_irq_number[can_number][0]].call_rate;
  can_health[can_number].irq1_call_rate = interrupts[can_irq_number[can_number][1]].call_rate;
#endif

  if (ir_reg != 0U) {
    // Clear error interrupts
    FDCANx->IR |= (FDCAN_IR_PED | FDCAN_IR_PEA | FDCAN_IR_EP | FDCAN_IR_BO | FDCAN_IR_RF0L);
#ifndef PANDA_BODY
    can_health[can_number].total_error_cnt += 1U;
    // Check for RX FIFO overflow
    if ((ir_reg & (FDCAN_IR_RF0L)) != 0U) {
      can_health[can_number].total_rx_lost_cnt += 1U;
    }
#endif
    // Cases:
    // 1. while multiplexing between buses 1 and 3 we are getting ACK errors that overwhelm CAN core, by resetting it recovers faster
    // 2. H7 gets stuck in bus off recovery state indefinitely
    if ((((last_error == CAN_ACK_ERROR) || (last_data_error == CAN_ACK_ERROR)) && (can_health[can_number].transmit_error_cnt > 127U)) ||
     ((ir_reg & FDCAN_IR_BO) != 0U)) {
      can_clear_send(FDCANx, can_number);
    }
  }
}

// ***************************** CAN *****************************
// FDFDCANx_IT1 IRQ Handler (TX)
static void process_can(uint8_t can_number) {
  if (can_number != 0xffU) {
    ENTER_CRITICAL();

    FDCAN_GlobalTypeDef *FDCANx = canif_from_can_num(can_number);
    uint8_t bus_number = bus_num_from_can_num(can_number);

    FDCANx->IR |= FDCAN_IR_TFE; // Clear Tx FIFO Empty flag

    if ((FDCANx->TXFQS & FDCAN_TXFQS_TFQF) == 0U) {
      CANPacket_t to_send = {0};
      if (can_pop(can_queues[bus_number], &to_send)) {
        if (can_check_checksum(&to_send)) {
#ifndef PANDA_BODY
          can_health[can_number].total_tx_cnt += 1U;
#endif

          // get the index of the next TX FIFO element (0 to FDCAN_TX_FIFO_EL_CNT - 1)
          uint32_t tx_index = min_u32((FDCANx->TXFQS >> FDCAN_TXFQS_TFQPI_Pos) & 0x1FU, FDCAN_TX_FIFO_EL_CNT - 1U);
          // only send if we have received a packet
          canfd_fifo *fifo = &fdcan_ram[can_number].tx_fifo[tx_index];

          fifo->header[0] = ((uint32_t)to_send.extended << 30) | ((to_send.extended != 0U) ? (uint32_t)to_send.addr : ((uint32_t)to_send.addr << 18));

          // If canfd_auto is set, outgoing packets will be automatically sent as CAN-FD if an incoming CAN-FD packet was seen
          // The host sets it, the body has no request for that
          bool fd = to_send.fd > 0U;
#ifndef PANDA_BODY
          if (bus_config[can_number].canfd_auto) {
            fd = bus_config[can_number].canfd_enabled;
          }
#endif
          uint32_t canfd_enabled_header = fd ? (1UL << 21) : 0UL;

          uint32_t brs_enabled_header = bus_config[can_number].brs_enabled ? (1UL << 20) : 0UL;
          fifo->header[1] = ((uint32_t)to_send.data_len_code << 16) | canfd_enabled_header | brs_enabled_header;

          uint32_t data_len_w = (GET_LEN(&to_send) + 3U) / 4U;
          for (uint32_t i = 0U; i < data_len_w; i++) {
            fifo->data_word[i] = read_u32(to_send.data, sizeof(to_send.data), i * 4U);
          }

          FDCANx->TXBAR = (1UL << tx_index);

          // Send back to USB
          CANPacket_t to_push = {0};

          to_push.fd = fd ? 1U : 0U;
          to_push.returned = 1U;
          to_push.rejected = 0U;
          to_push.extended = to_send.extended;
          to_push.addr = to_send.addr;
          to_push.bus = bus_number;
          to_push.data_len_code = to_send.data_len_code;
          (void)memcpy(to_push.data, to_send.data, dlc_to_len[to_push.data_len_code]);
          can_set_checksum(&to_push);

          can_push_rx(&to_push);
        } else {
#ifndef PANDA_BODY
          can_health[can_number].total_tx_checksum_error_cnt += 1U;
#endif
        }

        refresh_can_tx_slots_available();
      }
    }
    EXIT_CRITICAL();
  }
}

// FDFDCANx_IT0 IRQ Handler (RX and errors)
// blink blue when we are receiving CAN messages
static void can_rx(uint8_t can_number) {
  FDCAN_GlobalTypeDef *FDCANx = canif_from_can_num(can_number);
  uint8_t bus_number = bus_num_from_can_num(can_number);

  uint32_t ir_reg = FDCANx->IR;

  // Clear all new messages from Rx FIFO 0
  FDCANx->IR |= FDCAN_IR_RF0N;
  while ((FDCANx->RXF0S & FDCAN_RXF0S_F0FL) != 0U) {
#ifndef PANDA_BODY
    can_health[can_number].total_rx_cnt += 1U;
#endif
    // get the index of the next RX FIFO element (0 to FDCAN_RX_FIFO_0_EL_CNT - 1)
    uint32_t rx_fifo_idx = min_u32((FDCANx->RXF0S >> FDCAN_RXF0S_F0GI_Pos) & 0x3FU, FDCAN_RX_FIFO_0_EL_CNT - 1U);

    // Recommended to offset get index by at least +1 if RX FIFO is in overwrite mode and full (datasheet)
    if ((FDCANx->RXF0S & FDCAN_RXF0S_F0F) == FDCAN_RXF0S_F0F) {
      rx_fifo_idx = ((rx_fifo_idx + 1U) >= FDCAN_RX_FIFO_0_EL_CNT) ? 0U : (rx_fifo_idx + 1U);
#ifndef PANDA_BODY
      can_health[can_number].total_rx_lost_cnt += 1U; // At least one message was lost
#endif
    }

    CANPacket_t to_push = {0};
    const canfd_fifo *fifo = &fdcan_ram[can_number].rx_fifo_0[rx_fifo_idx];

    bool canfd_frame = ((fifo->header[1] >> 21) & 0x1U) != 0U;
    bool brs_frame = ((fifo->header[1] >> 20) & 0x1U) != 0U;

    to_push.fd = canfd_frame ? 1U : 0U;
    to_push.returned = 0U;
    to_push.rejected = 0U;
    to_push.extended = (uint8_t)((fifo->header[0] >> 30) & 0x1U);
    to_push.addr = ((to_push.extended != 0U) ? (fifo->header[0] & 0x1FFFFFFFU) : ((fifo->header[0] >> 18) & 0x7FFU));
    to_push.bus = bus_number;
    to_push.data_len_code = (uint8_t)((fifo->header[1] >> 16) & 0xFU);

    uint32_t data_len_w = (GET_LEN(&to_push) + 3U) / 4U;
    for (uint32_t i = 0U; i < data_len_w; i++) {
      write_u32(to_push.data, sizeof(to_push.data), i * 4U, fifo->data_word[i]);
    }
    can_set_checksum(&to_push);

    // forwarding
    mpu_safety_open();
    int32_t bus_fwd_num = safety_fwd_hook((int32_t)bus_number, (int32_t)to_push.addr);
    bool rx_valid = safety_rx_hook(&to_push);
#ifndef PANDA_BODY
    safety_rx_invalid += rx_valid ? 0U : 1U;
#else
    UNUSED(rx_valid);
#endif
    mpu_safety_close();
    if (bus_fwd_num >= 0) {
      CANPacket_t to_send = {0};

      to_send.fd = to_push.fd;
      to_send.returned = 0U;
      to_send.rejected = 0U;
      to_send.extended = to_push.extended;
      to_send.addr = to_push.addr;
      to_send.bus = to_push.bus;
      to_send.data_len_code = to_push.data_len_code;
      (void)memcpy(to_send.data, to_push.data, dlc_to_len[to_push.data_len_code]);
      can_set_checksum(&to_send);

      can_send(&to_send, (uint8_t)bus_fwd_num, true);
#ifndef PANDA_BODY
      can_health[can_number].total_fwd_cnt += 1U;
#endif
    }

    #ifdef PANDA_BODY
    body_can_rx(&to_push);
    #endif

    ignition_can_hook(&to_push);

    led_set(LED_BLUE, true);
    can_push_rx(&to_push);

    // Enable CAN FD and BRS if CAN FD message was received
    if (!(bus_config[can_number].canfd_enabled) && (canfd_frame)) {
      bus_config[can_number].canfd_enabled = true;
    }
    if (!(bus_config[can_number].brs_enabled) && (brs_frame)) {
      bus_config[can_number].brs_enabled = true;
    }

    // update read index
    FDCANx->RXF0A = rx_fifo_idx;
  }

  // Error handling
  if ((ir_reg & (FDCAN_IR_PED | FDCAN_IR_PEA | FDCAN_IR_EP | FDCAN_IR_BO | FDCAN_IR_RF0L)) != 0U) {
    update_can_health_pkt(can_number, ir_reg);
  }
}

static void fdcan1_it0_handler(void) { can_rx(0); }
static void fdcan1_it1_handler(void) { process_can(0); }

static void fdcan2_it0_handler(void) { can_rx(1); }
static void fdcan2_it1_handler(void) { process_can(1); }

static void fdcan3_it0_handler(void) { can_rx(2);  }
static void fdcan3_it1_handler(void) { process_can(2); }

static bool can_init(uint8_t can_number) {
  REGISTER_INTERRUPT(FDCAN1_IT0_IRQn, &fdcan1_it0_handler, CAN_INTERRUPT_RATE, FAULT_INTERRUPT_RATE_CAN_1)
  REGISTER_INTERRUPT(FDCAN1_IT1_IRQn, &fdcan1_it1_handler, CAN_INTERRUPT_RATE, FAULT_INTERRUPT_RATE_CAN_1)
  REGISTER_INTERRUPT(FDCAN2_IT0_IRQn, &fdcan2_it0_handler, CAN_INTERRUPT_RATE, FAULT_INTERRUPT_RATE_CAN_2)
  REGISTER_INTERRUPT(FDCAN2_IT1_IRQn, &fdcan2_it1_handler, CAN_INTERRUPT_RATE, FAULT_INTERRUPT_RATE_CAN_2)
  REGISTER_INTERRUPT(FDCAN3_IT0_IRQn, &fdcan3_it0_handler, CAN_INTERRUPT_RATE, FAULT_INTERRUPT_RATE_CAN_3)
  REGISTER_INTERRUPT(FDCAN3_IT1_IRQn, &fdcan3_it1_handler, CAN_INTERRUPT_RATE, FAULT_INTERRUPT_RATE_CAN_3)

  bool ret = can_set_speed(can_number);
  ret = llcan_init(canif_from_can_num(can_number)) && ret;
  // in case there are queued up messages
  process_can(can_number);
  return ret;
}

#endif  // BOARD_DRIVERS_FDCAN_H
