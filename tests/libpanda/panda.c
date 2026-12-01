#include "config.h"
#include "can.h"

bool can_init(uint8_t can_number) { return true; }
void process_can(uint8_t can_number) { }
//int safety_tx_hook(CANPacket_t *to_send) { return 1; }

typedef struct harness_configuration harness_configuration;
void can_tx_comms_resume_usb(void) { };
void can_tx_comms_resume_spi(void) { };
void fault_safe_state(void) { }
void mpu_safety_open(void) { }
void mpu_safety_close(void) { }

#include "health.h"
#include "sys/faults.h"
#include "libc.h"
#include "boards/board_declarations.h"
#include "opendbc/safety/safety.h"
#include "main_definitions.h"
#include "drivers/can_common.h"

// a safety mode with a reply hook, for the reply path's tests: the current mode, replying to every frame with its
// first byte inverted, by the given deadline (0: no reply)
static safety_hooks test_reply_hooks;
static uint32_t test_reply_deadline_us = 0U;
static uint32_t test_reply(const CANPacket_t *msg, uint8_t *data) {
  data[0] = ~msg->data[0];
  return test_reply_deadline_us;
}
void set_test_reply_hook(uint32_t deadline_us) {
  test_reply_hooks = *safety_a.setup.current_hooks;
  test_reply_hooks.reply = test_reply;
  safety_a.setup.current_hooks = &test_reply_hooks;
  safety_b.setup.current_hooks = &test_reply_hooks;
  test_reply_deadline_us = deadline_us;
}

can_ring *rx_q = &can_rx_q;
can_ring *tx1_q = &can_tx1_q;
can_ring *tx2_q = &can_tx2_q;
can_ring *tx3_q = &can_tx3_q;

#include "comms_definitions.h"
#include "can_comms.h"
