#ifndef BOARD_SYS_FAULTS_H
#define BOARD_SYS_FAULTS_H

#include "board/sys/sys.h"

#ifdef BOOTSTUB
// no debug output, health packet or safety mode here: a debugger can read what happened
static void fault_occurred(uint32_t fault) {
  static volatile uint32_t faults = 0U;
  faults |= fault;
}

static void fault_occurred_value(uint32_t fault, uint32_t value) {
  UNUSED(value);
  fault_occurred(fault);
}
#else

#ifdef PANDA_BODY
// the body has no health packet and no safety mode, its faults are only in the log
static void fault_occurred(uint32_t fault) {
  static uint32_t faults = 0U;
  if ((faults & fault) == 0U) {
    print("Temporary fault occurred: 0x"); puth(fault); print("\n");
  }
  faults |= fault;
}
#else
#define FAULT_STATUS_NONE 0U
#define FAULT_STATUS_TEMPORARY 1U
#define FAULT_STATUS_PERMANENT 2U

static uint8_t fault_status = FAULT_STATUS_NONE;
static uint32_t faults = 0U;

#if PERMANENT_FAULTS != 0U
static void fault_safe_state(void);
#endif

static void fault_occurred(uint32_t fault) {
  if ((faults & fault) == 0U) {
#if PERMANENT_FAULTS != 0U
    if ((PERMANENT_FAULTS & fault) != 0U) {
      print("Permanent fault occurred: 0x"); puth(fault); print("\n");
      fault_status = FAULT_STATUS_PERMANENT;
      fault_safe_state();
    } else
#endif
    {
      print("Temporary fault occurred: 0x"); puth(fault); print("\n");
      fault_status = (fault_status == FAULT_STATUS_PERMANENT) ? FAULT_STATUS_PERMANENT : FAULT_STATUS_TEMPORARY;
    }
  }
  faults |= fault;
}
#endif

#define FAULT_SITES 32U

typedef struct {
  const char *file;
  uint32_t line;
} fault_site_t;

// printed once per call site
static void fault_occurred_at(uint32_t fault, uint32_t value, const char *file, uint32_t line) {
  static fault_site_t sites[FAULT_SITES];
  static uint8_t site_cnt = 0U;
  bool seen = false;
  for (uint8_t i = 0U; i < site_cnt; i++) {
    seen = seen || ((sites[i].file == file) && (sites[i].line == line));
  }
  if (!seen && (site_cnt < FAULT_SITES)) {
    sites[site_cnt].file = file;
    sites[site_cnt].line = line;
    site_cnt++;
    print("Fault 0x"); puth(fault); print(" at "); print(file); print(":"); putd(line); print(" value 0x"); puth(value); print("\n");
  }
  fault_occurred(fault);
}

// a bit can be raised from several places, so each logs where it was raised
#define fault_occurred_value(fault, value) fault_occurred_at((fault), (value), __FILE__, __LINE__)

#endif

#endif  // BOARD_SYS_FAULTS_H
