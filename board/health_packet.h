#ifndef BOARD_HEALTH_PACKET_H
#define BOARD_HEALTH_PACKET_H

#include "board/bytes.h"
#include "board/comms_definitions.h"
#include "board/health.h"

// The bytes of the health packets on USB and SPI, in the order of the structs.
// tests/usbprotocol checks them against the structs and the host, and that they fit in one USB packet

static uint32_t put_u8(uint8_t resp[CTRL_RESP_MAX], uint32_t pos, uint8_t val) {
  resp[pos] = val;
  return pos + 1U;
}

static uint32_t put_u16(uint8_t resp[CTRL_RESP_MAX], uint32_t pos, uint16_t val) {
  uint32_t next = put_u8(resp, pos, (uint8_t)(val & 0xFFU));
  return put_u8(resp, next, (uint8_t)(val >> 8U));
}

static uint32_t put_u32(uint8_t resp[CTRL_RESP_MAX], uint32_t pos, uint32_t val) {
  write_u32(resp, CTRL_RESP_MAX, pos, val);
  return pos + 4U;
}

static uint32_t write_health_packet(uint8_t resp[CTRL_RESP_MAX], const struct health_t *health) {
  uint32_t pos = 0U;
  pos = put_u32(resp, pos, health->uptime_pkt);
  pos = put_u16(resp, pos, health->voltage_pkt);
  pos = put_u16(resp, pos, health->current_pkt);
  pos = put_u32(resp, pos, health->safety_tx_blocked_pkt);
  pos = put_u32(resp, pos, health->safety_rx_invalid_pkt);
  pos = put_u32(resp, pos, health->tx_buffer_overflow_pkt);
  pos = put_u32(resp, pos, health->rx_buffer_overflow_pkt);
  pos = put_u32(resp, pos, health->faults_pkt);
  pos = put_u16(resp, pos, health->flags_pkt);
  pos = put_u8(resp, pos, health->car_harness_status_pkt);
  pos = put_u8(resp, pos, health->safety_mode_pkt);
  pos = put_u16(resp, pos, health->safety_param_pkt);
  pos = put_u8(resp, pos, health->fault_status_pkt);
  pos = put_u16(resp, pos, health->alternative_experience_pkt);
  pos = put_u8(resp, pos, health->interrupt_load_pkt);
  pos = put_u8(resp, pos, health->fan_power);
  pos = put_u16(resp, pos, health->spi_error_count_pkt);
  pos = put_u16(resp, pos, health->sbu1_voltage_mV);
  pos = put_u16(resp, pos, health->sbu2_voltage_mV);
  pos = put_u16(resp, pos, health->sound_output_level_pkt);
  pos = put_u8(resp, pos, health->temperature_pkt);
  return pos;
}

static uint32_t write_can_health_packet(uint8_t resp[CTRL_RESP_MAX], const can_health_t *health) {
  uint32_t pos = 0U;
  pos = put_u8(resp, pos, health->bus_off);
  pos = put_u32(resp, pos, health->bus_off_cnt);
  pos = put_u8(resp, pos, health->error_warning);
  pos = put_u8(resp, pos, health->error_passive);
  pos = put_u8(resp, pos, health->last_error);
  pos = put_u8(resp, pos, health->last_stored_error);
  pos = put_u8(resp, pos, health->last_data_error);
  pos = put_u8(resp, pos, health->last_data_stored_error);
  pos = put_u8(resp, pos, health->receive_error_cnt);
  pos = put_u8(resp, pos, health->transmit_error_cnt);
  pos = put_u32(resp, pos, health->total_error_cnt);
  pos = put_u32(resp, pos, health->total_tx_lost_cnt);
  pos = put_u32(resp, pos, health->total_rx_lost_cnt);
  pos = put_u32(resp, pos, health->total_tx_cnt);
  pos = put_u32(resp, pos, health->total_rx_cnt);
  pos = put_u32(resp, pos, health->total_fwd_cnt);
  pos = put_u32(resp, pos, health->total_tx_checksum_error_cnt);
  pos = put_u16(resp, pos, health->can_speed);
  pos = put_u16(resp, pos, health->can_data_speed);
  pos = put_u8(resp, pos, health->canfd_enabled);
  pos = put_u8(resp, pos, health->brs_enabled);
  pos = put_u8(resp, pos, health->canfd_non_iso);
  pos = put_u32(resp, pos, health->irq0_call_rate);
  pos = put_u32(resp, pos, health->irq1_call_rate);
  pos = put_u32(resp, pos, health->irq2_call_rate);
  pos = put_u32(resp, pos, health->can_core_reset_cnt);
  return pos;
}

#endif  // BOARD_HEALTH_PACKET_H
