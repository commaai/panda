#ifndef BOARD_MAIN_COMMS_H
#define BOARD_MAIN_COMMS_H

#include "board/signature.h"

// Prototypes
static void set_safety_mode(uint16_t mode, uint16_t param);
#ifdef ALLOW_DEBUG
static void self_test_inject(uint8_t test);
#endif
static bool is_car_safety_mode(uint16_t mode);

// kbps multiplied by 10, the bit timing is computed with a division by the speed
#define CAN_SPEED_MIN 100U

// ********************* Globals **********************
// main.c's state that the health packet reports or the control requests set
static uint32_t uptime_cnt = 0;
static uint16_t reset_flags = 0U;

// heartbeat state
static uint32_t heartbeat_counter = 0;
static uint32_t heartbeat_tick_counter = 0;        // 8Hz
static bool heartbeat_lost = false;
static bool heartbeat_disabled = false;            // set over USB

// siren state
static bool siren_enabled = false;

_Static_assert(sizeof(struct health_t) <= USBPACKET_MAX_SIZE, "health packet must fit in one USB packet");
_Static_assert(sizeof(can_health_t) <= USBPACKET_MAX_SIZE, "CAN health packet must fit in one USB packet");
_Static_assert(sizeof(GITVERSION) <= USBPACKET_MAX_SIZE, "version must fit in one USB packet");

static uint32_t get_health_pkt(uint8_t resp[CTRL_RESP_MAX]) {
  struct health_t health = {0};

  health.uptime_pkt = uptime_cnt;
  health.voltage_pkt = (uint16_t)min_u32(current_board->read_voltage_mV(), 0xFFFFU);
  health.current_pkt = (uint16_t)min_u32(current_board->read_current_mA(), 0xFFFFU);

  health.flags_pkt = 0U;
  health.flags_pkt |= harness_check_ignition() ? HEALTH_FLAG_IGNITION_LINE : 0U;
  health.flags_pkt |= ignition_can ? HEALTH_FLAG_IGNITION_CAN : 0U;
  health.flags_pkt |= safety.controls_allowed ? HEALTH_FLAG_CONTROLS_ALLOWED : 0U;
  health.flags_pkt |= power_save_enabled ? HEALTH_FLAG_POWER_SAVE_ENABLED : 0U;
  health.flags_pkt |= heartbeat_lost ? HEALTH_FLAG_HEARTBEAT_LOST : 0U;
  health.flags_pkt |= safety.safety_rx_checks_invalid ? HEALTH_FLAG_SAFETY_RX_CHECKS_INVALID : 0U;
  health.flags_pkt |= bootkick_reset_triggered ? HEALTH_FLAG_SOM_RESET_TRIGGERED : 0U;
  health.flags_pkt |= heartbeat_disabled ? HEALTH_FLAG_HEARTBEAT_DISABLED : 0U;
  health.flags_pkt |= reset_flags;

  health.safety_tx_blocked_pkt = safety_tx_blocked;
  health.safety_rx_invalid_pkt = safety_rx_invalid;
  health.tx_buffer_overflow_pkt = tx_buffer_overflow;
  health.rx_buffer_overflow_pkt = rx_buffer_overflow;
  health.car_harness_status_pkt = harness.status;
  health.safety_mode_pkt = (uint8_t)(safety_setup.current_safety_mode);
  health.safety_param_pkt = safety_setup.current_safety_param;
  health.alternative_experience_pkt = (uint16_t)safety_setup.alternative_experience;

  health.spi_error_count_pkt = spi_error_count;

  health.fault_status_pkt = fault_status;
  health.faults_pkt = faults;

  float interrupt_load_scaled = (clamp_f32(interrupt_load, 0.0f, 1.0f) * 255.0f) + 0.5f;
  health.interrupt_load_pkt = (uint8_t)interrupt_load_scaled;

  health.fan_power = fan_state.power;

  health.sbu1_voltage_mV = harness.sbu1_voltage_mV;
  health.sbu2_voltage_mV = harness.sbu2_voltage_mV;

  health.sound_output_level_pkt = sound_output_level;

  float temperature_encoded = (clamp_f32(dts_get_temperature(), -40.0f, 214.5f) + 40.0f) + 0.5f;
  health.temperature_pkt = (uint8_t)temperature_encoded;

  (void)memcpy(resp, &health, sizeof(health));
  return sizeof(health);
}

// Endpoint 2 is only used by the bootstub for flashing.
void comms_endpoint2_write(const uint8_t *data, uint32_t len) {
  UNUSED(data);
  UNUSED(len);
}

#ifdef ALLOW_DEBUG
// cppcheck-suppress misra-c2025-dir-1.2 ; must not be inlined, the call has to push onto the stack that 0xf0 moves into the guard
static void __attribute__((noinline)) stack_guard_hit(void) {
  volatile uint32_t frame[4];
  frame[0] = 0U;
  frame[1] = 0U;
  frame[2] = 0U;
  frame[3] = 0U;
  UNUSED(frame[0]);
}
#endif

static bool is_speed_valid(uint32_t speed, const uint32_t *all_speeds, uint8_t len) {
  bool ret = false;
  for (uint8_t i = 0U; i < len; i++) {
    if (all_speeds[i] == speed) {
      ret = true;
    }
  }
  return ret;
}

// cppcheck-suppress misra-c2025-8.13 ; the prototype is shared with the host
int32_t comms_control_handler(ControlPacket_t *req, uint8_t resp[CTRL_RESP_MAX]) {
  static const char version[] = GITVERSION;
  // kbps multiplied by 10
  static const uint32_t speeds[] = {100U, 200U, 500U, 1000U, 1250U, 2500U, 5000U, 10000U};
  static const uint32_t data_speeds[] = {100U, 200U, 500U, 1000U, 1250U, 2500U, 5000U, 10000U, 20000U, 50000U};
  uint32_t resp_len = 0;
  uint32_t time;

  bool reset_requested = false;
  switch (req->request) {
    // **** 0xa8: get microsecond timer
    case 0xa8:
      time = microsecond_timer_get();
      WORD_TO_BYTE_ARRAY(resp, time);
      resp_len = 4U;
      break;
    // **** 0xb0: set IR power
    case 0xb0:
      current_board->set_ir_power((uint8_t)req->param1);
      break;
    // **** 0xb1: set fan power
    case 0xb1:
      fan_set_power((uint8_t)req->param1);
      break;
    // **** 0xb2: get fan rpm
    case 0xb2:
      resp[0] = (uint8_t)fan_state.rpm;
      resp[1] = (uint8_t)(fan_state.rpm >> 8U);
      resp_len = 2;
      break;
    // **** 0xb5: request deep sleep, wakes on CAN or SBU
    #ifdef ALLOW_DEBUG
    case 0xb5:
      set_safety_mode(SAFETY_SILENT, 0U);
      set_power_save_state(true);
      stop_mode_requested = true;
      break;
    #endif
    // **** 0xb6: read debug logs
    case 0xb6:
      while ((resp_len < req->length) && (resp_len < USBPACKET_MAX_SIZE)) {
        if (!debug_get_char((char*)&resp[resp_len])) {
          break;
        }
        ++resp_len;
      }
      break;
    // **** 0xc0: reset communications state
    case 0xc0:
      comms_can_reset();
      break;
    // **** 0xc1: get hardware type
    case 0xc1:
      resp[0] = hw_type;
      resp_len = 1;
      break;
    // **** 0xc2: CAN health stats
    case 0xc2:
      {
        uint16_t can_number = req->param1;
        if (can_number < PANDA_CAN_CNT) {
          update_can_health_pkt((uint8_t)can_number, 0U);
          can_health[can_number].can_speed = (uint16_t)(bus_config[can_number].can_speed / 10U);
          can_health[can_number].can_data_speed = (uint16_t)(bus_config[can_number].can_data_speed / 10U);
          can_health[can_number].canfd_enabled = bus_config[can_number].canfd_enabled ? 1U : 0U;
          can_health[can_number].brs_enabled = bus_config[can_number].brs_enabled ? 1U : 0U;
          can_health[can_number].canfd_non_iso = bus_config[can_number].canfd_non_iso ? 1U : 0U;
          resp_len = sizeof(can_health[can_number]);
          (void)memcpy(resp, (const uint8_t *)(&can_health[can_number]), resp_len);
        }
      }
      break;
    // **** 0xc3: fetch MCU UID
    case 0xc3:
      (void)memcpy(resp, ((uint8_t *)UID_BASE), 12);
      resp_len = 12;
      break;
    // **** 0xc4: get interrupt call rate
    case 0xc4:
      if (req->param1 < NUM_INTERRUPTS) {
        uint32_t load = interrupts[req->param1].call_rate;
        WORD_TO_BYTE_ARRAY(resp, load);
        resp_len = 4U;
      }
      break;
    // **** 0xc5: DEBUG: drive relay
    case 0xc5:
      set_intercept_relay((req->param1 & 0x1U) != 0U, (req->param1 & 0x2U) != 0U);
      break;
    // **** 0xc6: DEBUG: read SOM GPIO
    case 0xc6:
      resp[0] = current_board->read_som_gpio() ? 1U : 0U;
      resp_len = 1;
      break;
    // **** 0xd0: fetch serial (aka the provisioned dongle ID)
    case 0xd0:
      // addresses are OTP
      if (req->param1 == 1U) {
        (void)memcpy(resp, (uint8_t *)DEVICE_SERIAL_NUMBER_ADDRESS, 0x10);
        resp_len = 0x10;
      } else {
        get_provision_chunk(resp);
        resp_len = PROVISION_CHUNK_LEN;
      }
      break;
    // **** 0xd1: enter bootloader mode
    case 0xd1:
      // this allows reflashing of the bootstub
      if (req->param1 == 0U) {
        // only allow bootloader entry on debug builds
        #ifdef ALLOW_DEBUG
        print("-> entering bootloader\n");
        enter_bootloader_mode = ENTER_BOOTLOADER_MAGIC;
        NVIC_SystemReset();
        #endif
      } else if (req->param1 == 1U) {
        print("-> entering softloader\n");
        enter_bootloader_mode = ENTER_SOFTLOADER_MAGIC;
        NVIC_SystemReset();
      } else {
        print("Bootloader mode invalid\n");
      }
      break;
    // **** 0xd2: get health packet
    case 0xd2:
      resp_len = get_health_pkt(resp);
      break;
    // **** 0xd3: get first 64 bytes of signature
    case 0xd3:
      resp_len = get_signature_chunk(resp, 0U);
      break;
    // **** 0xd4: get second 64 bytes of signature
    case 0xd4:
      resp_len = get_signature_chunk(resp, SIGNATURE_CHUNK_LEN);
      break;
    // **** 0xd6: get version
    case 0xd6:
      (void)memcpy(resp, version, sizeof(version));
      resp_len = sizeof(version) - 1U;
      break;
    // **** 0xd8: reset ST
    case 0xd8:
      reset_requested = true;
      break;
    // **** 0xdb: set OBD CAN multiplexing mode
    case 0xdb:
      current_board->set_can_mode((req->param1 == 1U) ? CAN_MODE_OBD_CAN2 : CAN_MODE_NORMAL);
      break;
    // **** 0xdc: set safety mode
    case 0xdc:
      set_safety_mode(req->param1, (uint16_t)req->param2);
      break;
    // **** 0xdd: get health and CAN packet versions
    case 0xdd: {
      uint32_t versions[2] = {HEALTH_PACKET_VERSION, CAN_PACKET_VERSION_HASH};
      (void)memcpy(resp, (uint8_t *)versions, sizeof(versions));
      resp_len = sizeof(versions);
      break;
    }
    // **** 0xde: set can bitrate
    case 0xde:
      if ((req->param1 < PANDA_CAN_CNT) && (req->param2 >= CAN_SPEED_MIN) &&
           is_speed_valid(req->param2, speeds, sizeof(speeds)/sizeof(speeds[0]))) {
        bus_config[req->param1].can_speed = req->param2;
        bool ret = can_init(can_num_from_bus_num(req->param1));
        UNUSED(ret);
      }
      break;
    // **** 0xdf: set alternative experience
    case 0xdf:
      // you can only set this if you are in a non car safety mode
      if (!is_car_safety_mode(safety_setup.current_safety_mode)) {
        mpu_safety_open();
        safety_alternative_experience((int32_t)req->param1);
        mpu_safety_close();
      }
      break;
    // **** 0xe5: set CAN loopback (for testing)
    #ifdef ALLOW_DEBUG
    case 0xe5:
      can_mode.loopback = req->param1 > 0U;
      can_init_all();
      break;
    #endif
    // **** 0xe6: set custom clock source period and pulse length
    case 0xe6:
      clock_source_set_timer_params(req->param1, req->param2);
      break;
    // **** 0xe7: set power save state
    case 0xe7:
      // power save only outside car safety modes
      set_power_save_state((req->param1 != 0U) && !is_car_safety_mode(safety_setup.current_safety_mode));
      break;
    // **** 0xe8: set can-fd auto swithing mode
    case 0xe8:
      if (req->param1 < PANDA_CAN_CNT) {
        bus_config[req->param1].canfd_auto = req->param2 > 0U;
      }
      break;
    #ifdef ALLOW_DEBUG
    // **** 0xea: inject fault, for testing
    case 0xea:
      if (req->param1 < 32U) {
        fault_occurred(1UL << req->param1);
      }
      break;
    // **** 0xeb: inject HardFault, for testing
    case 0xeb:
      // cppcheck-suppress misra-c2025-dir-1.2 ; an undefined instruction, the one fault C can't cause on purpose
      __builtin_trap();
      // cppcheck-suppress misra-c2025-2.1 ; a trap doesn't return, but rule 16.3 needs the break after it
      break;
    // **** 0xec: inject NMI, for testing
    case 0xec:
      SCB->ICSR = SCB_ICSR_NMIPENDSET_Msk;
      break;
    // **** 0xee: write controls_allowed outside safety, for testing
    case 0xee:
      safety.controls_allowed = !safety.controls_allowed;
      break;
    // **** 0xf0: run the stack into its MPU guard, for testing
    case 0xf0:
      __set_MSP((uint32_t)&stack_guard + 32U);
      stack_guard_hit();
      break;
    // **** 0xed: inject self-test failure, for testing
    case 0xed:
      self_test_inject((uint8_t)req->param1);
      break;
    // **** 0xef: break an interrupt or the clock check, for testing
    case 0xef:
      if (req->param1 == 0U) {
        nvic_disable(TICK_TIMER_IRQ);
      } else if (req->param1 == 1U) {
        nvic_disable(INTERRUPT_TIMER_IRQ);
      } else if (req->param1 == 2U) {
        // the tick handler runs without its flag
        NVIC_SetPendingIRQ(TICK_TIMER_IRQ);
      } else if (req->param1 == 3U) {
        // halves the counts per LSI capture
        register_set(&(TIM16->PSC), 1U, 0xFFFFU);
      } else if (req->param1 == 4U) {
        // an unused IRQ, outside nvic_enable
        NVIC_EnableIRQ(WWDG_IRQn);
      } else if (req->param1 == 5U) {
        NVIC_SetPriority(WWDG_IRQn, 1U);
      } else if (req->param1 == 6U) {
        // the interrupt timer handler runs without its flag
        NVIC_SetPendingIRQ(INTERRUPT_TIMER_IRQ);
      } else if (req->param1 == 7U) {
        // re-enable the tick disabled by 0
        nvic_enable(TICK_TIMER_IRQ);
      } else if ((req->param1 == 8U) && (req->param2 < NUM_INTERRUPTS)) {
        // one more call than the limit allows
        interrupts[req->param2].call_counter = interrupts[req->param2].max_call_rate;
        // pended in the register, param2 is a number and not an IRQn_Type
        NVIC->ISPR[req->param2 >> 5U] = 1UL << (req->param2 & 0x1FU);
      } else {
        // not a test, nothing to break
      }
      break;
    // **** 0xf5: break a read-back or cross-check, for testing
    case 0xf5:
      if (req->param1 == 0U) {
        relay_readback_inject = true;
      } else if (req->param1 == 1U) {
        register_set(&(INTERRUPT_TIMER->PSC), (INTERRUPT_TIMER->PSC * 23U) / 20U, 0xFFFFU);
      } else if (req->param1 == 2U) {
        ADC3_COMMON->CCR &= ~ADC_CCR_VREFEN;
      } else if (req->param1 == 3U) {
        register_set(&(TICK_TIMER->PSC), (TICK_TIMER->PSC * 23U) / 20U, 0xFFFFU);
      } else if (req->param1 == 4U) {
        // raw writes, outside the register map
        FDCAN1->IE ^= FDCAN_IE_TCFE;
      } else if (req->param1 == 5U) {
        RCC->APB1LENR |= RCC_APB1LENR_TIM13EN;
      } else if (req->param1 == 6U) {
        harness_adc2_offset_mV = 500U;
      } else if (req->param1 == 7U) {
        // a third MPU region, on unused FMC space
        MPU->RNR = MPU_REGION_STACK_GUARD + 1U;
        MPU->RBAR = 0x60000000U;
        MPU->RASR = mpu_rasr(ARM_MPU_AP_FULL, ARM_MPU_REGION_SIZE_32B);
      } else {
        // no such injection
      }
      break;
    #endif
    // **** 0xf1: Clear CAN ring buffer.
    case 0xf1:
      {
        uint16_t bus = req->param1;
        if (bus == 0xFFFFU) {
          print("Clearing CAN Rx queue\n");
          can_clear(&can_rx_q);
        } else if (bus < PANDA_CAN_CNT) {
          print("Clearing CAN Tx queue\n");
          can_clear(can_queues[bus]);
        } else {
          print("Clearing CAN CAN ring buffer failed: wrong bus number\n");
        }
      }
      break;
    // **** 0xf3: Heartbeat. Resets heartbeat counter.
    case 0xf3:
      {
        heartbeat_counter = 0U;
        heartbeat_tick_counter = 0U;
        heartbeat_lost = false;
        heartbeat_disabled = false;
        mpu_safety_open();
        safety_heartbeat(req->param1 == 1U);
        mpu_safety_close();
        break;
      }
    // **** 0xf6: set siren enabled
    case 0xf6:
      siren_enabled = (req->param1 != 0U);
      break;
    // **** 0xf8: disable heartbeat checks
    case 0xf8:
      if (!is_car_safety_mode(safety_setup.current_safety_mode)) {
        heartbeat_disabled = true;
      }
      break;
    // **** 0xf9: set CAN FD data bitrate
    case 0xf9:
      if ((req->param1 < PANDA_CAN_CNT) && (req->param2 >= CAN_SPEED_MIN) &&
           is_speed_valid(req->param2, data_speeds, sizeof(data_speeds)/sizeof(data_speeds[0]))) {
        bus_config[req->param1].can_data_speed = req->param2;
        bus_config[req->param1].canfd_enabled = (req->param2 >= bus_config[req->param1].can_speed);
        bus_config[req->param1].brs_enabled = (req->param2 > bus_config[req->param1].can_speed);
        bool ret = can_init(can_num_from_bus_num(req->param1));
        UNUSED(ret);
      }
      break;
    // **** 0xfc: set CAN FD non-ISO mode
    case 0xfc:
      if (req->param1 < PANDA_CAN_CNT) {
        bus_config[req->param1].canfd_non_iso = (req->param2 != 0U);
        bool ret = can_init(can_num_from_bus_num(req->param1));
        UNUSED(ret);
      }
      break;
    default:
      print("NO HANDLER ");
      puth(req->request);
      print("\n");
      break;
  }
  if (reset_requested) {
    NVIC_SystemReset();
  }
  return (int32_t)resp_len;
}

#endif  // BOARD_MAIN_COMMS_H
