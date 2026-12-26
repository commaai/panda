#ifndef BOARD_BODY_CAN_H
#define BOARD_BODY_CAN_H

#include "board/config.h"
#include "board/body/body.h"
#include <stdbool.h>
#include <stdint.h>

#include "board/can.h"
#include "board/health.h"
#include "board/body/boards/board_declarations.h"
#include "board/drivers/drivers.h"
#include "opendbc/safety/declarations.h"

#define BODY_CAN_ADDR_MOTOR_SPEED        0x201U
#define BODY_CAN_ADDR_VAR_VALUES         0x202U
#define BODY_CAN_ADDR_BODY_DATA          0x203U
#define BODY_CAN_ADDR_V2_ID              0x222U
#define BODY_CAN_MOTOR_SPEED_PERIOD_US   10000U
#define BODY_CAN_CMD_TIMEOUT_US          100000U
#define BODY_BUS_NUMBER                  0U

static uint32_t last_can_cmd_timestamp_us = 0U;

static void body_can_send_motor_speeds(uint8_t bus, float left_speed_rpm, float right_speed_rpm) {
  static uint8_t counter = 0U;
  CANPacket_t pkt = {0};
  pkt.bus = bus;
  pkt.addr = BODY_CAN_ADDR_MOTOR_SPEED;
  pkt.data_len_code = 8U;
  uint16_t left_speed_deci = (uint16_t)(int16_t)left_speed_rpm;
  // the right motor is mounted the other way around
  uint16_t right_speed_deci = 0U - (uint16_t)(int16_t)right_speed_rpm;
  pkt.data[0] = (uint8_t)(left_speed_deci >> 8U);
  pkt.data[1] = (uint8_t)(left_speed_deci & 0xFFU);
  pkt.data[2] = (uint8_t)(right_speed_deci >> 8U);
  pkt.data[3] = (uint8_t)(right_speed_deci & 0xFFU);
  pkt.data[4] = 0U;
  pkt.data[5] = 0U;
  pkt.data[6] = counter;
  can_set_checksum(&pkt);
  can_send(&pkt, bus, true);
  counter++;
}

static void body_can_send_var_values(uint8_t bus, bool motors_enabled, uint8_t fault, uint8_t left_z_errcode, uint8_t right_z_errcode) {
  CANPacket_t pkt = {0};
  pkt.bus = bus;
  pkt.addr = BODY_CAN_ADDR_VAR_VALUES;
  pkt.data_len_code = 3U;
  pkt.data[0] = 1U |  // ignition, these are only sent with it on
                 (motors_enabled ? 2U : 0U) | ((fault & 0x3FU) << 2U);
  pkt.data[1] = left_z_errcode;
  pkt.data[2] = right_z_errcode;
  can_set_checksum(&pkt);
  can_send(&pkt, bus, true);
}

static void body_can_send_body_data(uint8_t bus, uint8_t mcu_temp_raw, uint16_t voltage_raw, uint8_t percentage, bool charger_connected) {
  CANPacket_t pkt = {0};
  pkt.bus = bus;
  pkt.addr = BODY_CAN_ADDR_BODY_DATA;
  pkt.data_len_code = 4U;
  pkt.data[0] = mcu_temp_raw;
  pkt.data[1] = (uint8_t)(voltage_raw >> 8U);
  pkt.data[2] = (uint8_t)(voltage_raw & 0xFFU);
  pkt.data[3] = (charger_connected ? 1U : 0U) | ((percentage & 0x7FU) << 1U);
  can_set_checksum(&pkt);
  can_send(&pkt, bus, true);
}

static void body_can_process_target(int16_t left_target_deci_rpm, int16_t right_target_deci_rpm) {
  float left_rpm = (float)left_target_deci_rpm * 0.1f;
  float right_rpm = (float)right_target_deci_rpm * 0.1f;
  rpm_left = (int32_t)left_rpm;
  rpm_right = (int32_t)right_rpm;
  last_can_cmd_timestamp_us = microsecond_timer_get();
}

static void body_can_rx(const CANPacket_t *msg) {
  if ((msg->addr == 0x250U) && (GET_LEN(msg) >= 4U)) {
    uint32_t left_target_deci_rpm = ((uint32_t)msg->data[0] << 8U) | msg->data[1];
    uint32_t right_target_deci_rpm = ((uint32_t)msg->data[2] << 8U) | msg->data[3];
    body_can_process_target((int16_t)left_target_deci_rpm, (int16_t)right_target_deci_rpm);
  }
}

static void body_can_init(void) {
  last_can_cmd_timestamp_us = 0U;
  can_mode.silent = false;
  (void)set_safety_hooks(SAFETY_BODY, 0U);
  set_gpio_output(CAN_TRANSCEIVER_EN_PORT, CAN_TRANSCEIVER_EN_PIN, false); // Enable CAN transceiver
  can_init_all();
}

static void body_can_periodic(uint32_t now, bool charging) {
  if ((last_can_cmd_timestamp_us != 0U) &&
      ((now - last_can_cmd_timestamp_us) >= BODY_CAN_CMD_TIMEOUT_US)) {
    rpm_left = 0;
    rpm_right = 0;
    last_can_cmd_timestamp_us = 0U;
  }

  static uint32_t last_motor_speed_tx_us = 0;
  if ((now - last_motor_speed_tx_us) >= BODY_CAN_MOTOR_SPEED_PERIOD_US) {
    float left_speed_rpm = motor_encoder_get_speed_rpm(BODY_MOTOR_LEFT);
    float right_speed_rpm = motor_encoder_get_speed_rpm(BODY_MOTOR_RIGHT);
    bool motors_enabled = enable_motors;
    uint16_t voltage_raw = batt_voltage_raw;
    uint16_t percentage = batt_percentage;
    body_can_send_motor_speeds(BODY_BUS_NUMBER, left_speed_rpm, right_speed_rpm);
    body_can_send_var_values(BODY_BUS_NUMBER, motors_enabled, 0U, motor_get_error_code(BODY_MOTOR_LEFT), motor_get_error_code(BODY_MOTOR_RIGHT));
    body_can_send_body_data(BODY_BUS_NUMBER, 0U, voltage_raw, (uint8_t)percentage, charging);

    // Send message on 0x222 to identify as body v2
    CANPacket_t id_pkt = {0};
    id_pkt.bus = BODY_BUS_NUMBER;
    id_pkt.addr = BODY_CAN_ADDR_V2_ID;
    id_pkt.data_len_code = 1U;
    id_pkt.data[0] = 1U;
    can_set_checksum(&id_pkt);
    can_send(&id_pkt, BODY_BUS_NUMBER, true);

    last_motor_speed_tx_us = now;
  }
}

#endif  // BOARD_BODY_CAN_H
