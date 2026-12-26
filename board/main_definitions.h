#ifndef BOARD_MAIN_DEFINITIONS_H
#define BOARD_MAIN_DEFINITIONS_H

#include "board/drivers/drivers.h"

// ********************* Globals **********************
static uint8_t hw_type = 0;
static uint32_t uptime_cnt = 0;
static uint16_t reset_flags = 0U;

// heartbeat state
static uint32_t heartbeat_counter = 0;
static uint32_t heartbeat_tick_counter = 0;        // 8Hz
static bool heartbeat_lost = false;
static bool heartbeat_disabled = false;            // set over USB

// siren state
static bool siren_enabled = false;

#endif  // BOARD_MAIN_DEFINITIONS_H
