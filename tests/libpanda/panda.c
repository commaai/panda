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

// static in the firmware, so MISRA's 19.1 can be checked for all of their callers. The tests call them by these names
#define can_pop firmware_can_pop
#define can_push firmware_can_push
#include "drivers/can_common.h"
#undef can_pop
#undef can_push
bool can_pop(can_ring *q, CANPacket_t *elem) { return firmware_can_pop(q, elem); }
bool can_push(can_ring *q, const CANPacket_t *elem) { return firmware_can_push(q, elem); }

can_ring *rx_q = &can_rx_q;
can_ring *tx1_q = &can_tx1_q;
can_ring *tx2_q = &can_tx2_q;
can_ring *tx3_q = &can_tx3_q;

#include "comms_definitions.h"
#include "can_comms.h"
