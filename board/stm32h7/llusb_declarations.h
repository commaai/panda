#ifndef BOARD_STM32H7_LLUSB_DECLARATIONS_H
#define BOARD_STM32H7_LLUSB_DECLARATIONS_H

#define USBx            USB_OTG_HS
#define USBx_DEVICE     ((USB_OTG_DeviceTypeDef *)((uint32_t)USBx + USB_OTG_DEVICE_BASE))
#define USBx_DFIFO(i)   *(__IO uint32_t *)((uint32_t)USBx + USB_OTG_FIFO_BASE + ((i) * USB_OTG_FIFO_SIZE))
#define USBx_PCGCCTL    *(__IO uint32_t *)((uint32_t)USBx + USB_OTG_PCGCCTL_BASE)

#define USBD_FS_TRDT_VALUE        6UL
#define USB_OTG_SPEED_FULL        3U
#define DCFG_FRAME_INTERVAL_80    0U

static inline USB_OTG_INEndpointTypeDef *USBx_INEP(uint32_t ep) {
  return (USB_OTG_INEndpointTypeDef *)((uint32_t)USBx + USB_OTG_IN_ENDPOINT_BASE + (ep * USB_OTG_EP_REG_SIZE));
}

static inline USB_OTG_OUTEndpointTypeDef *USBx_OUTEP(uint32_t ep) {
  return (USB_OTG_OUTEndpointTypeDef *)((uint32_t)USBx + USB_OTG_OUT_ENDPOINT_BASE + (ep * USB_OTG_EP_REG_SIZE));
}

static void usb_irqhandler(void);

#endif  // BOARD_STM32H7_LLUSB_DECLARATIONS_H
