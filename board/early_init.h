#ifndef BOARD_EARLY_INIT_H
#define BOARD_EARLY_INIT_H

// Early bringup
#define ENTER_BOOTLOADER_MAGIC 0xdeadbeefU
#define ENTER_SOFTLOADER_MAGIC 0xdeadc0deU
#define BOOT_NORMAL 0xdeadb111U

extern void *g_pfnVectors;
extern uint32_t enter_bootloader_mode;

typedef void (*bootloader_fcn)(void);

// called by the reset handler in board/stm32h7/startup_stm32h7x5xx.s, each firmware implements it
void initialize_hardware_early(void);

static void jump_to_bootloader(void) {
  // do enter bootloader
  enter_bootloader_mode = 0;

  bootloader_fcn bootloader = *(const bootloader_fcn *)BOOTLOADER_ADDRESS;

  // jump to bootloader
  enable_interrupts();
  if (bootloader != NULL) {
    bootloader();
  }

  // reset on exit
  enter_bootloader_mode = BOOT_NORMAL;
  NVIC_SystemReset();
}

static void early_initialization(void) {
  // Reset global critical depth
  disable_interrupts();
  global_critical_depth = 0;

  // Init register and interrupt tables
  init_registers();

  // after it's been in the bootloader, things are initted differently, so we reset
  if ((enter_bootloader_mode != BOOT_NORMAL) &&
      (enter_bootloader_mode != ENTER_BOOTLOADER_MAGIC) &&
      (enter_bootloader_mode != ENTER_SOFTLOADER_MAGIC)) {
    enter_bootloader_mode = BOOT_NORMAL;
    NVIC_SystemReset();
  }

  // if wrong chip, reboot
  volatile unsigned int id = DBGMCU->IDCODE;
  if ((id & 0xFFFU) != MCU_IDCODE) {
    enter_bootloader_mode = ENTER_BOOTLOADER_MAGIC;
  }

  // setup interrupt table
  register_set(&(SCB->VTOR), (uint32_t)&g_pfnVectors, SCB_VTOR_TBLOFF_Msk);

  // early GPIOs float everything
  early_gpio_float();

  detect_board_type();

  if (enter_bootloader_mode == ENTER_BOOTLOADER_MAGIC) {
    led_init();
    led_set(LED_GREEN, true);
    jump_to_bootloader();
  }
}

// we might hit NMI / HardFault close to brown-out.
// we don't want to infinitely loop, so let's set a logging cookie and reset.
#define NMI_COOKIE 0x4E4D4921U
#define HARDFAULT_COOKIE 0x48464C54U
extern uint32_t fault_cookie;
extern uint32_t fault_cfsr;
extern uint32_t fault_addr;
extern uint32_t fault_pc;

// what the core stacks on an exception, panda only runs on the MSP
typedef struct {
  uint32_t r[4];
  uint32_t r12;
  uint32_t lr;
  uint32_t pc;
  uint32_t xpsr;
} exception_frame;

static void fault_record(uint32_t cookie, const exception_frame *frame) {
  fault_cookie = cookie;
  if (cookie == HARDFAULT_COOKIE) {
    fault_cfsr = SCB->CFSR;
    if ((fault_cfsr & SCB_CFSR_MMARVALID_Msk) != 0U) {
      fault_addr = SCB->MMFAR;
    } else {
      fault_addr = SCB->BFAR;
    }
  }
  // a failed stacking leaves no frame to read
  fault_pc = ((SCB->CFSR & (SCB_CFSR_MSTKERR_Msk | SCB_CFSR_STKERR_Msk)) == 0U) ? frame->pc : 0U;
  NVIC_SystemReset();
}

// called by NMI_Handler and HardFault_Handler in board/stm32h7/startup_stm32h7x5xx.s
void nmi_record(const exception_frame *frame);
void hardfault_record(const exception_frame *frame);

void nmi_record(const exception_frame *frame) {
  fault_record(NMI_COOKIE, frame);
}

void hardfault_record(const exception_frame *frame) {
  fault_record(HARDFAULT_COOKIE, frame);
}

#endif  // BOARD_EARLY_INIT_H
