#ifndef BOARD_DRIVERS_CAN_COMMON_H
#define BOARD_DRIVERS_CAN_COMMON_H

#include "board/can.h"
#include "board/health.h"
#include "board/comms_definitions.h"
#include "board/drivers/drivers.h"
#include "opendbc/safety/ignition.h"

typedef struct {
  // only accessed in critical sections
  uint32_t w_ptr;
  uint32_t r_ptr;
  uint32_t fifo_size;
  CANPacket_t *elems;
} can_ring;

typedef struct {
  uint8_t bus_lookup;
  uint8_t can_num_lookup;
  uint32_t can_speed;
  uint32_t can_data_speed;
  bool canfd_auto;
  bool canfd_enabled;
  bool brs_enabled;
  bool canfd_non_iso;
} bus_config_t;

// defined in fdcan.h, which is included after this
static bool can_init(uint8_t can_number);
static void process_can(uint8_t can_number);

static uint32_t safety_tx_blocked = 0;
static uint32_t safety_rx_invalid = 0;
static uint32_t tx_buffer_overflow = 0;
static uint32_t rx_buffer_overflow = 0;

static can_health_t can_health[PANDA_CAN_CNT] = {{0}, {0}, {0}};

static bool can_silent = true;

// ********************* instantiate queues *********************
#define CAN_RX_BUFFER_SIZE 4096U
#define CAN_TX_BUFFER_SIZE 416U

_Static_assert(sizeof(CANPacket_t) == 72U, "the queues must fit in their RAM");

// ITCM RAM and DTCM RAM are the fastest for Cortex-M7 core access. The linker script puts tx1 and tx2 in the ITCM RAM
// and rx, too big for these, in the AXI SRAM. The startup code doesn't clear those two, ram_test_startup does
static CANPacket_t elems_rx_q[CAN_RX_BUFFER_SIZE] = {0};
static CANPacket_t elems_tx1_q[CAN_TX_BUFFER_SIZE] = {0};
static CANPacket_t elems_tx2_q[CAN_TX_BUFFER_SIZE] = {0};
static CANPacket_t elems_tx3_q[CAN_TX_BUFFER_SIZE] = {0};

static can_ring can_rx_q = { .w_ptr = 0U, .r_ptr = 0U, .fifo_size = CAN_RX_BUFFER_SIZE, .elems = elems_rx_q };
static can_ring can_tx1_q = { .w_ptr = 0U, .r_ptr = 0U, .fifo_size = CAN_TX_BUFFER_SIZE, .elems = elems_tx1_q };
static can_ring can_tx2_q = { .w_ptr = 0U, .r_ptr = 0U, .fifo_size = CAN_TX_BUFFER_SIZE, .elems = elems_tx2_q };
static can_ring can_tx3_q = { .w_ptr = 0U, .r_ptr = 0U, .fifo_size = CAN_TX_BUFFER_SIZE, .elems = elems_tx3_q };

static can_ring *const can_queues[PANDA_CAN_CNT] = {&can_tx1_q, &can_tx2_q, &can_tx3_q};

// ********************* interrupt safe queue *********************
static bool can_pop(can_ring *q, CANPacket_t *elem) {
  bool ret = false;

  ENTER_CRITICAL();
  uint32_t r_ptr = q->r_ptr;
  if ((q->w_ptr != r_ptr) && (r_ptr < q->fifo_size)) {
    *elem = q->elems[r_ptr];
    if ((r_ptr + 1U) == q->fifo_size) {
      q->r_ptr = 0;
    } else {
      q->r_ptr += 1U;
    }
    ret = true;
  }
  EXIT_CRITICAL();

  return ret;
}

static bool can_push(can_ring *q, const CANPacket_t *elem) {
  bool ret = false;
  uint32_t next_w_ptr;

  ENTER_CRITICAL();
  uint32_t w_ptr = q->w_ptr;
  if ((w_ptr + 1U) == q->fifo_size) {
    next_w_ptr = 0;
  } else {
    next_w_ptr = w_ptr + 1U;
  }
  if ((next_w_ptr != q->r_ptr) && (w_ptr < q->fifo_size)) {
    q->elems[w_ptr] = *elem;
    q->w_ptr = next_w_ptr;
    ret = true;
  }
  EXIT_CRITICAL();
  if (!ret) {
    print("can_push failed!\n");
  }
  return ret;
}

static uint32_t can_slots_empty(const can_ring *q) {
  uint32_t ret = 0;

  ENTER_CRITICAL();
  if (q->w_ptr >= q->r_ptr) {
    ret = q->fifo_size - 1U - q->w_ptr + q->r_ptr;
  } else {
    ret = q->r_ptr - q->w_ptr - 1U;
  }
  EXIT_CRITICAL();

  return ret;
}

static void can_clear(can_ring *q) {
  ENTER_CRITICAL();
  q->w_ptr = 0;
  q->r_ptr = 0;
  EXIT_CRITICAL();
  // handle TX buffer full with zero ECUs awake on the bus
  refresh_can_tx_slots_available();
}

// assign CAN numbering
// bus num: CAN Bus numbers in panda, sent to/from USB
//    Min: 0; Max: 127; Bit 7 marks message as receipt (bus 129 is receipt for but 1)
// cans: Look up MCU can interface from bus number
// can number: numeric lookup for MCU CAN interfaces (0 = CAN1, 1 = CAN2, etc);
// bus_lookup: Translates from 'can number' to 'bus number'.
// can_num_lookup: Translates from 'bus number' to 'can number'.
// forwarding bus: If >= 0, forward all messages from this bus to the specified bus.

// Helpers
// Panda:       Bus 0=CAN1   Bus 1=CAN2   Bus 2=CAN3
static bus_config_t bus_config[PANDA_CAN_CNT] = {
  { .bus_lookup = 0U, .can_num_lookup = 0U, .can_speed = 5000U, .can_data_speed = 20000U, .canfd_auto = false, .canfd_enabled = false, .brs_enabled = false, .canfd_non_iso = false },
  { .bus_lookup = 1U, .can_num_lookup = 1U, .can_speed = 5000U, .can_data_speed = 20000U, .canfd_auto = false, .canfd_enabled = false, .brs_enabled = false, .canfd_non_iso = false },
  { .bus_lookup = 2U, .can_num_lookup = 2U, .can_speed = 5000U, .can_data_speed = 20000U, .canfd_auto = false, .canfd_enabled = false, .brs_enabled = false, .canfd_non_iso = false },
};

static inline uint8_t bus_num_from_can_num(uint32_t can_number) {
  return bus_config[can_number].bus_lookup;
}

static uint8_t can_num_from_bus_num(uint32_t bus_number) {
  return bus_config[bus_number].can_num_lookup;
}

static void can_init_all(void) {
  for (uint8_t i=0U; i < PANDA_CAN_CNT; i++) {
    bus_config[i].canfd_enabled = false;
    can_clear(can_queues[i]);
    (void)can_init(i);
  }
}

static void can_set_orientation(bool flipped) {
  bus_config[0].bus_lookup = flipped ? 2U : 0U;
  bus_config[0].can_num_lookup = flipped ? 2U : 0U;
  bus_config[2].bus_lookup = flipped ? 0U : 2U;
  bus_config[2].can_num_lookup = flipped ? 0U : 2U;
}

static bool can_tx_check_min_slots_free(uint32_t min) {
  bool ret = true;
  for (uint8_t i = 0U; i < PANDA_CAN_CNT; i++) {
    if (can_slots_empty(can_queues[i]) < min) {
      ret = false;
    }
  }
  return ret;
}

static uint8_t can_checksum(const CANPacket_t *packet) {
  uint8_t header[CANPACKET_HEAD_SIZE] = {0};
  can_pack_header(packet, header);
  uint8_t checksum = header[0] ^ header[1] ^ header[2] ^ header[3] ^ header[4];
  uint32_t len = GET_LEN(packet);
  for (uint32_t i = 0U; i < len; i++) {
    checksum ^= packet->data[i];
  }
  return checksum;
}

static void can_set_checksum(CANPacket_t *packet) {
  packet->checksum = can_checksum(packet);
}

static bool can_check_checksum(const CANPacket_t *packet) {
  uint8_t checksum = can_checksum(packet);
  return packet->checksum == checksum;
}

static void can_send(CANPacket_t *to_push, uint8_t bus_number, bool skip_tx_hook) {
  bool tx_allowed = skip_tx_hook;
  if (!tx_allowed) {
    mpu_safety_open();
    tx_allowed = safety_tx_hook(to_push);
    mpu_safety_close();
  }
  if (tx_allowed) {
    if (bus_number < PANDA_CAN_CNT) {
      // add CAN packet to send queue
      tx_buffer_overflow += can_push(can_queues[bus_number], to_push) ? 0U : 1U;
      process_can(can_num_from_bus_num(bus_number));
    }
  } else {
    safety_tx_blocked += 1U;
    to_push->returned = 0U;
    to_push->rejected = 1U;

    // data changed
    can_set_checksum(to_push);
    rx_buffer_overflow += can_push(&can_rx_q, to_push) ? 0U : 1U;
  }
}

static bool is_speed_valid(uint32_t speed, const uint32_t *all_speeds, uint8_t len) {
  bool ret = false;
  for (uint8_t i = 0U; i < len; i++) {
    if (all_speeds[i] == speed) {
      ret = true;
    }
  }
  return ret;
}

#endif  // BOARD_DRIVERS_CAN_COMMON_H
