#ifndef BOARD_PROVISION_H
#define BOARD_PROVISION_H

#include "board/flash_layout.h"

// this is where we manage the dongle ID assigned during our
// manufacturing. aside from this, there's a UID for the MCU

static void get_provision_chunk(uint8_t *resp) {
  bool provisioned = false;
  for (uint32_t i = 0U; i < sizeof(provision_chunk); i++) {
    resp[i] = provision_chunk[i];
    // erased flash
    provisioned = provisioned || (resp[i] != 0xFFU);
  }
  if (!provisioned) {
    static const uint8_t test_chunk[] = "unprovisioned\x00\x00\x00" "testing123\x00\x00\xa3\xa6\x99\xec";
    (void)memcpy(resp, test_chunk, sizeof(provision_chunk));
  }
}

#endif  // BOARD_PROVISION_H
