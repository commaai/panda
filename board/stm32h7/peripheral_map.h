#ifndef BOARD_STM32H7_PERIPHERAL_MAP_H
#define BOARD_STM32H7_PERIPHERAL_MAP_H

#include "stm32h7xx.h"

// The objects that the hardware has at fixed addresses. C can't place an object at an address without a cast, so the
// linker script does it, in peripheral_map.ld: a new one needs a line in both files, and in
// tests/misra/external_api_vectors.txt.
// Each peripheral is an array of one: its name is a pointer to its registers, like CMSIS's macro of the same name, which
// is removed from stm32h725xx.h. SCB, NVIC and MPU are declared in core_cm7.h, since its functions use them.

#ifndef PANDA_BODY
// A register that holds an address is a pointer here, so nothing is converted: to what a DMA only reads, or its peripheral.
// Set it with register_set_address()
typedef const volatile void *volatile address_register;
// and to a buffer that a DMA writes. Set it with register_set_buffer()
typedef volatile void *volatile buffer_register;

typedef struct {
  volatile uint32_t CR;
  volatile uint32_t NDTR;
  address_register PAR;
  address_register M0AR;
  address_register M1AR;
  volatile uint32_t FCR;
} dma_stream_from_memory;

typedef struct {
  volatile uint32_t CR;
  volatile uint32_t NDTR;
  address_register PAR;
  buffer_register M0AR;
  volatile uint32_t M1AR;  // only for two buffers
  volatile uint32_t FCR;
} dma_stream_to_memory;

_Static_assert(sizeof(dma_stream_from_memory) == sizeof(DMA_Stream_TypeDef), "DMA stream layout");
_Static_assert(sizeof(dma_stream_to_memory) == sizeof(DMA_Stream_TypeDef), "DMA stream layout");
#endif

#ifdef PANDA_APP
typedef struct {
  volatile uint32_t CR;
  volatile uint32_t NDTR;
  address_register PAR;
  buffer_register M0AR;
  buffer_register M1AR;
  volatile uint32_t FCR;
} dma_stream_to_two_buffers;

typedef struct {
  volatile uint32_t CCR;
  volatile uint32_t CNDTR;
  address_register CPAR;
  address_register CM0AR;
  address_register CM1AR;
} bdma_channel_from_memory;

typedef struct {
  volatile uint32_t CCR;
  volatile uint32_t CNDTR;
  address_register CPAR;
  buffer_register CM0AR;
  buffer_register CM1AR;
} bdma_channel_to_memory;

_Static_assert(sizeof(dma_stream_to_two_buffers) == sizeof(DMA_Stream_TypeDef), "DMA stream layout");
_Static_assert(sizeof(bdma_channel_from_memory) == sizeof(BDMA_Channel_TypeDef), "BDMA channel layout");
_Static_assert(sizeof(bdma_channel_to_memory) == sizeof(BDMA_Channel_TypeDef), "BDMA channel layout");
#endif

extern TIM_TypeDef TIM2[1];
extern TIM_TypeDef TIM3[1];
extern TIM_TypeDef TIM5[1];
extern TIM_TypeDef TIM6[1];
extern TIM_TypeDef TIM7[1];
extern SPI_TypeDef SPI4[1];
extern I2C_TypeDef I2C5[1];
extern FDCAN_GlobalTypeDef FDCAN1[1];
extern FDCAN_GlobalTypeDef FDCAN2[1];
extern FDCAN_GlobalTypeDef FDCAN3[1];
extern PWR_TypeDef PWR[1];
extern DAC_TypeDef DAC1[1];
extern DTS_TypeDef DTS[1];
extern SYSCFG_TypeDef SYSCFG[1];
extern EXTI_TypeDef EXTI[1];
extern TIM_TypeDef TIM1[1];
extern TIM_TypeDef TIM8[1];
extern TIM_TypeDef TIM12[1];
extern TIM_TypeDef TIM16[1];
extern SAI_TypeDef SAI4[1];
extern SAI_Block_TypeDef SAI4_Block_A[1];
extern SAI_Block_TypeDef SAI4_Block_B[1];
extern DFSDM_Channel_TypeDef DFSDM1_Channel0[1];
extern DFSDM_Channel_TypeDef DFSDM1_Channel3[1];
extern DFSDM_Filter_TypeDef DFSDM1_Filter0[1];
extern RCC_TypeDef RCC[1];
extern FLASH_TypeDef FLASH[1];
extern GPIO_TypeDef GPIOA[1];
extern GPIO_TypeDef GPIOB[1];
extern GPIO_TypeDef GPIOC[1];
extern GPIO_TypeDef GPIOD[1];
extern GPIO_TypeDef GPIOE[1];
extern GPIO_TypeDef GPIOF[1];
extern GPIO_TypeDef GPIOG[1];
extern GPIO_TypeDef GPIOH[1];
extern ADC_TypeDef ADC1[1];
extern ADC_TypeDef ADC2[1];
extern ADC_TypeDef ADC3[1];
extern ADC_Common_TypeDef ADC3_COMMON[1];
extern BDMA_TypeDef BDMA[1];
#ifdef PANDA_APP
extern bdma_channel_to_memory BDMA_Channel0[1];
extern bdma_channel_from_memory BDMA_Channel1[1];
#endif
extern RAMECC_MonitorTypeDef RAMECC1_Monitor1[1];
extern RAMECC_MonitorTypeDef RAMECC1_Monitor2[1];
extern RAMECC_MonitorTypeDef RAMECC1_Monitor3[1];
extern RAMECC_MonitorTypeDef RAMECC1_Monitor4[1];
extern RAMECC_MonitorTypeDef RAMECC1_Monitor6[1];
extern RAMECC_MonitorTypeDef RAMECC2_Monitor1[1];
extern RAMECC_MonitorTypeDef RAMECC2_Monitor2[1];
extern RAMECC_MonitorTypeDef RAMECC2_Monitor3[1];
extern RAMECC_MonitorTypeDef RAMECC3_Monitor1[1];
extern DMAMUX_Channel_TypeDef DMAMUX2_Channel0[1];
extern DMAMUX_Channel_TypeDef DMAMUX2_Channel1[1];
extern DMA_TypeDef DMA2[1];
#ifndef PANDA_BODY
extern dma_stream_to_memory DMA2_Stream2[1];
extern dma_stream_from_memory DMA2_Stream3[1];
#endif
#ifdef PANDA_APP
extern dma_stream_to_memory DMA2_Stream7[1];
#endif
extern DMA_TypeDef DMA1[1];
#ifdef PANDA_APP
extern dma_stream_to_two_buffers DMA1_Stream0[1];
extern dma_stream_from_memory DMA1_Stream1[1];
#endif
extern DMAMUX_Channel_TypeDef DMAMUX1_Channel0[1];
extern DMAMUX_Channel_TypeDef DMAMUX1_Channel1[1];
extern DMAMUX_Channel_TypeDef DMAMUX1_Channel10[1];
extern DMAMUX_Channel_TypeDef DMAMUX1_Channel11[1];
extern DBGMCU_TypeDef DBGMCU[1];

// ******************** USB ********************

#define USB_ENDPOINTS 9U

extern USB_OTG_GlobalTypeDef USBx[1];
extern USB_OTG_DeviceTypeDef USBx_DEVICE[1];
extern USB_OTG_INEndpointTypeDef USBx_INEPS[USB_ENDPOINTS];
extern USB_OTG_OUTEndpointTypeDef USBx_OUTEPS[USB_ENDPOINTS];
extern volatile uint32_t USBx_PCGCCTL;
// every word of an endpoint's window is its FIFO
extern volatile uint32_t USBx_DFIFO[USB_ENDPOINTS][USB_OTG_FIFO_SIZE / 4U];

// ******************** flash and ROM ********************

// unique ID of the MCU
extern const uint8_t mcu_uid[12];
// factory calibration of VREFINT, at 3.3V
extern const uint16_t vrefint_cal;
// written once in the factory, at the end of the last flash sector
extern const uint8_t device_serial_number[0x10];
extern const uint8_t provision_chunk[0x20];
// the ROM bootloader, starts with its vector table
extern const uint32_t system_bootloader[2];

// Addresses as numbers, for the registers that hold more than the address. The linker script stores them in flash
extern const uint32_t vector_table_address;
extern const uint32_t safety_start_address;
extern const uint32_t stack_guard_address;

#endif  // BOARD_STM32H7_PERIPHERAL_MAP_H
