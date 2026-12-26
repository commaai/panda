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
#define comms_can_read firmware_comms_can_read
#define comms_can_write firmware_comms_can_write
#define comms_can_reset firmware_comms_can_reset
#define can_slots_empty firmware_can_slots_empty
#define can_set_checksum firmware_can_set_checksum
#include "drivers/can_common.h"
#undef can_pop
#undef can_push
#undef can_slots_empty
#undef can_set_checksum
bool can_pop(can_ring *q, CANPacket_t *elem) { return firmware_can_pop(q, elem); }
bool can_push(can_ring *q, const CANPacket_t *elem) { return firmware_can_push(q, elem); }
uint32_t can_slots_empty(const can_ring *q) { return firmware_can_slots_empty(q); }
void can_set_checksum(CANPacket_t *packet) { firmware_can_set_checksum(packet); }

can_ring *rx_q = &can_rx_q;
can_ring *tx1_q = &can_tx1_q;
can_ring *tx2_q = &can_tx2_q;
can_ring *tx3_q = &can_tx3_q;

#include "comms_definitions.h"
#include "can_comms.h"
#undef comms_can_read
#undef comms_can_write
#undef comms_can_reset
int32_t comms_can_read(uint8_t *data, uint32_t max_len) { return firmware_comms_can_read(data, max_len); }
void comms_can_write(const uint8_t *data, uint32_t len) { firmware_comms_can_write(data, len); }
void comms_can_reset(void) { firmware_comms_can_reset(); }

#include "health_packet.h"
uint32_t health_packet(uint8_t *resp, const struct health_t *health) { return write_health_packet(resp, health); }
uint32_t can_health_packet(uint8_t *resp, const can_health_t *health) { return write_can_health_packet(resp, health); }
