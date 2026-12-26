#ifndef BOARD_STM32H7_LLUSB_DECLARATIONS_H
#define BOARD_STM32H7_LLUSB_DECLARATIONS_H

#define USBD_FS_TRDT_VALUE        6UL
#define USB_OTG_SPEED_FULL        3U
#define DCFG_FRAME_INTERVAL_80    0U

static inline USB_OTG_INEndpointTypeDef *USBx_INEP(uint32_t ep) {
  return &USBx_INEPS[ep];
}

static inline USB_OTG_OUTEndpointTypeDef *USBx_OUTEP(uint32_t ep) {
  return &USBx_OUTEPS[ep];
}

static void usb_irqhandler(void);

#endif  // BOARD_STM32H7_LLUSB_DECLARATIONS_H
