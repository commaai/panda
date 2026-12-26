#ifndef BOARD_HEALTH_H
#define BOARD_HEALTH_H

// The host gets these fields in this order, little endian and without padding, see board/health_packet.h.
// python/__init__.py reads the layout from here, and the packet version is a hash of this file and can_health.h

#define HEALTH_FLAG_IGNITION_LINE            (1U << 0)
#define HEALTH_FLAG_IGNITION_CAN             (1U << 1)
#define HEALTH_FLAG_CONTROLS_ALLOWED         (1U << 2)
#define HEALTH_FLAG_POWER_SAVE_ENABLED       (1U << 3)
#define HEALTH_FLAG_HEARTBEAT_LOST           (1U << 4)
#define HEALTH_FLAG_SAFETY_RX_CHECKS_INVALID (1U << 5)
#define HEALTH_FLAG_SOM_RESET_TRIGGERED      (1U << 6)
#define HEALTH_FLAG_NMI_RESET                (1U << 7)
#define HEALTH_FLAG_HARDFAULT_RESET          ((uint16_t)1U << 8)
#define HEALTH_FLAG_HEARTBEAT_DISABLED       ((uint16_t)1U << 9)

struct health_t {
  uint32_t uptime_pkt;
  uint16_t voltage_pkt;
  uint16_t current_pkt;
  uint32_t safety_tx_blocked_pkt;
  uint32_t safety_rx_invalid_pkt;
  uint32_t tx_buffer_overflow_pkt;
  uint32_t rx_buffer_overflow_pkt;
  uint32_t faults_pkt;
  uint16_t flags_pkt;
  uint8_t car_harness_status_pkt;
  uint8_t safety_mode_pkt;
  uint16_t safety_param_pkt;
  uint8_t fault_status_pkt;
  uint16_t alternative_experience_pkt;
  uint8_t interrupt_load_pkt;
  uint8_t fan_power;
  uint16_t spi_error_count_pkt;
  uint16_t sbu1_voltage_mV;
  uint16_t sbu2_voltage_mV;
  uint16_t sound_output_level_pkt;
  uint8_t temperature_pkt;
};

#endif  // BOARD_HEALTH_H
