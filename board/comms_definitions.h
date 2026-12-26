#ifndef BOARD_COMMS_DEFINITIONS_H
#define BOARD_COMMS_DEFINITIONS_H

typedef struct {
  uint8_t request;
  uint16_t param1;
  uint16_t param2;
  uint16_t length;
} __attribute__((packed)) ControlPacket_t;

// the response of a control request fits in one USB packet, SPI has space for more
#define CTRL_RESP_MAX 0x40U
int32_t comms_control_handler(ControlPacket_t *req, uint8_t resp[CTRL_RESP_MAX]);
void comms_endpoint2_write(const uint8_t *data, uint32_t len);
void comms_can_write(const uint8_t *data, uint32_t len);
int32_t comms_can_read(uint8_t *data, uint32_t max_len);
void comms_can_reset(void);

#endif  // BOARD_COMMS_DEFINITIONS_H
