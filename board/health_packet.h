#ifndef BOARD_HEALTH_PACKET_H
#define BOARD_HEALTH_PACKET_H

#include "board/bytes.h"
#include "board/can_health.h"
#include "board/comms_definitions.h"
#include "board/health.h"

// The bytes of the health packets on USB and SPI. tests/usbprotocol checks them against the structs and the host

#define HEALTH_PACKET_SIZE 48U
#define CAN_HEALTH_PACKET_SIZE 64U
_Static_assert(HEALTH_PACKET_SIZE <= CTRL_RESP_MAX, "health packet must fit in one USB packet");
_Static_assert(CAN_HEALTH_PACKET_SIZE <= CTRL_RESP_MAX, "CAN health packet must fit in one USB packet");

static uint32_t write_health_packet(uint8_t resp[CTRL_RESP_MAX], const struct health_t *health) {
  write_u32(resp, CTRL_RESP_MAX, 0U, health->uptime_pkt);
  write_u16(&resp[4], health->voltage_pkt);
  write_u16(&resp[6], health->current_pkt);
  write_u32(resp, CTRL_RESP_MAX, 8U, health->safety_tx_blocked_pkt);
  write_u32(resp, CTRL_RESP_MAX, 12U, health->safety_rx_invalid_pkt);
  write_u32(resp, CTRL_RESP_MAX, 16U, health->tx_buffer_overflow_pkt);
  write_u32(resp, CTRL_RESP_MAX, 20U, health->rx_buffer_overflow_pkt);
  write_u32(resp, CTRL_RESP_MAX, 24U, health->faults_pkt);
  write_u16(&resp[28], health->flags_pkt);
  resp[30] = health->car_harness_status_pkt;
  resp[31] = health->safety_mode_pkt;
  write_u16(&resp[32], health->safety_param_pkt);
  resp[34] = health->fault_status_pkt;
  write_u16(&resp[35], health->alternative_experience_pkt);
  resp[37] = health->interrupt_load_pkt;
  resp[38] = health->fan_power;
  write_u16(&resp[39], health->spi_error_count_pkt);
  write_u16(&resp[41], health->sbu1_voltage_mV);
  write_u16(&resp[43], health->sbu2_voltage_mV);
  write_u16(&resp[45], health->sound_output_level_pkt);
  resp[47] = health->temperature_pkt;
  return HEALTH_PACKET_SIZE;
}

static uint32_t write_can_health_packet(uint8_t resp[CTRL_RESP_MAX], const can_health_t *health) {
  resp[0] = health->bus_off;
  write_u32(resp, CTRL_RESP_MAX, 1U, health->bus_off_cnt);
  resp[5] = health->error_warning;
  resp[6] = health->error_passive;
  resp[7] = health->last_error;
  resp[8] = health->last_stored_error;
  resp[9] = health->last_data_error;
  resp[10] = health->last_data_stored_error;
  resp[11] = health->receive_error_cnt;
  resp[12] = health->transmit_error_cnt;
  write_u32(resp, CTRL_RESP_MAX, 13U, health->total_error_cnt);
  write_u32(resp, CTRL_RESP_MAX, 17U, health->total_tx_lost_cnt);
  write_u32(resp, CTRL_RESP_MAX, 21U, health->total_rx_lost_cnt);
  write_u32(resp, CTRL_RESP_MAX, 25U, health->total_tx_cnt);
  write_u32(resp, CTRL_RESP_MAX, 29U, health->total_rx_cnt);
  write_u32(resp, CTRL_RESP_MAX, 33U, health->total_fwd_cnt);
  write_u32(resp, CTRL_RESP_MAX, 37U, health->total_tx_checksum_error_cnt);
  write_u16(&resp[41], health->can_speed);
  write_u16(&resp[43], health->can_data_speed);
  resp[45] = health->canfd_enabled;
  resp[46] = health->brs_enabled;
  resp[47] = health->canfd_non_iso;
  write_u32(resp, CTRL_RESP_MAX, 48U, health->irq0_call_rate);
  write_u32(resp, CTRL_RESP_MAX, 52U, health->irq1_call_rate);
  write_u32(resp, CTRL_RESP_MAX, 56U, health->irq2_call_rate);
  write_u32(resp, CTRL_RESP_MAX, 60U, health->can_core_reset_cnt);
  return CAN_HEALTH_PACKET_SIZE;
}

#endif  // BOARD_HEALTH_PACKET_H
