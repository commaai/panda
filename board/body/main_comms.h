#ifndef BOARD_BODY_MAIN_COMMS_H
#define BOARD_BODY_MAIN_COMMS_H

#include "board/config.h"
#include "board/body/body.h"
#include "board/signature.h"

// Endpoint 2 is only used by the bootstub for flashing.
void comms_endpoint2_write(const uint8_t *data, uint32_t len) {
  UNUSED(data);
  UNUSED(len);
}

// cppcheck-suppress misra-c2025-8.13 ; the prototype is shared with the host
int32_t comms_control_handler(ControlPacket_t *req, uint8_t resp[CTRL_RESP_MAX]) {
  static const char version[] = GITVERSION;
  uint32_t resp_len = 0;

  bool reset_requested = false;
  switch (req->request) {
    // **** 0xb6: read debug logs
    case 0xb6:
      while ((resp_len < req->length) && (resp_len < USBPACKET_MAX_SIZE)) {
        if (!debug_get_char((char*)&resp[resp_len])) {
          break;
        }
        ++resp_len;
      }
      break;
    // **** 0xc1: get hardware type
    case 0xc1:
      resp[0] = hw_type;
      resp_len = 1;
      break;

    // **** 0xd1: enter bootloader mode
    case 0xd1:
      if (req->param1 == 0U) {
        print("-> entering bootloader\n");
        enter_bootloader_mode = ENTER_BOOTLOADER_MAGIC;
        NVIC_SystemReset();
      } else if (req->param1 == 1U) {
        print("-> entering softloader\n");
        enter_bootloader_mode = ENTER_SOFTLOADER_MAGIC;
        NVIC_SystemReset();
      } else {
        print("Bootloader mode invalid\n");
      }
      break;

    // **** 0xd3/0xd4: signature bytes
    case 0xd3:
      resp_len = get_signature_chunk(resp, 0U);
      break;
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

    // **** 0xdd: get healthpacket and CANPacket version hashes
    case 0xdd: {
      uint32_t versions[2] = {HEALTH_PACKET_VERSION, CAN_PACKET_VERSION_HASH};
      (void)memcpy(resp, (uint8_t *)versions, sizeof(versions));
      resp_len = sizeof(versions);
      break;
    }

    // **** 0xb3: set motor speeds
    case 0xb3:
      rpm_left = (int16_t)req->param1;
      rpm_right = (int16_t)req->param2;
      break;

    // **** 0xb4: enable/disable motors
    case 0xb4:
      enable_motors = (req->param1 == 1U);
      if (req->param1 != 1U) {
        rpm_left = 0;
        rpm_right = 0;
      }
      break;

    default:
      // Ignore unhandled requests
      break;
  }
  if (reset_requested) {
    NVIC_SystemReset();
  }
  return (int32_t)resp_len;
}

#endif  // BOARD_BODY_MAIN_COMMS_H
