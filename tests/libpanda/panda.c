#include "config.h"
#include "can.h"

static bool can_init(uint8_t can_number) { return true; }
static void process_can(uint8_t can_number) { }
//int safety_tx_hook(CANPacket_t *to_send) { return 1; }

typedef struct harness_configuration harness_configuration;
static void can_tx_comms_resume_usb(void) { };
static void can_tx_comms_resume_spi(void) { };
static void mpu_safety_open(void) { }
static void mpu_safety_close(void) { }

#include "health.h"
#include "sys/faults.h"
#include "libc.h"
#include "boards/board_declarations.h"
#include "opendbc/safety/safety.h"
#include "main_definitions.h"
#include "drivers/can_common.h"

can_ring *rx_q = &can_rx_q;
can_ring *tx1_q = &can_tx1_q;
can_ring *tx2_q = &can_tx2_q;
can_ring *tx3_q = &can_tx3_q;

// CANPacket_t is opendbc's, and so is its layout. libpanda_py only sees it through these
const uint32_t can_packet_size = sizeof(CANPacket_t);
uint32_t can_packet_addr(const CANPacket_t *p) { return p->addr; }
uint8_t can_packet_bus(const CANPacket_t *p) { return p->bus; }
uint8_t can_packet_data_len_code(const CANPacket_t *p) { return p->data_len_code; }
uint8_t can_packet_data(const CANPacket_t *p, uint8_t i) { return p->data[i]; }
void can_packet_set(CANPacket_t *p, uint32_t addr, bool extended, uint8_t bus, uint8_t data_len_code, const uint8_t *data) {
  p->addr = addr;
  p->extended = extended ? 1U : 0U;
  p->bus = bus;
  p->data_len_code = data_len_code;
  for (uint8_t i = 0U; i < GET_LEN(p); i++) {
    p->data[i] = data[i];
  }
}

uint32_t get_safety_tx_blocked(void) { return safety_tx_blocked; }
uint32_t get_tx_checksum_error_cnt(uint8_t can_number) { return can_health[can_number].total_tx_checksum_error_cnt; }

#include "can_comms.h"
