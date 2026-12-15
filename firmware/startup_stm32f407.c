/*
 * PillOS startup for STM32F407 (Discovery / F407VG)
 *
 *   - vector table in .isr_vector (must sit at 0x08000000)
 *   - Reset_Handler copies .data, zeroes .bss, calls main()
 *   - unused interrupts alias Default_Handler (weak); the table is
 *     padded with Default_Handler out to the F407's last IRQ (81) so a
 *     stray interrupt anywhere lands in the fault path, not in code
 *   - faults print over UART and reset instead of locking up silently
 */
#include <stdint.h>
#include "stm32f407_regs.h"

extern uint32_t _sidata[];
extern uint32_t _sdata[];
extern uint32_t _edata[];
extern uint32_t _sbss[];
extern uint32_t _ebss[];
extern uint32_t _estack[];

int main(void);

void Reset_Handler(void)
{
    uint32_t *src = _sidata;
    uint32_t *dst = _sdata;
    while (dst < _edata) {
        *dst++ = *src++;
    }

    dst = _sbss;
    while (dst < _ebss) {
        *dst++ = 0u;
    }

    main();

    for (;;) {
        /* main() is not supposed to return (scheduler runs forever). */
    }
}

static void fault_puts(const char *s)
{
    while (*s != '\0') {
        uint32_t spin = 100000u;
        while ((USART1->SR & USART_SR_TXE) == 0u && spin > 0u) {
            spin--;
        }
        USART1->DR = (uint32_t)(uint8_t)*s;
        s++;
    }
}

void Default_Handler(void)
{
    fault_puts("\r\n!! PillOS fault (unhandled interrupt) - rebooting\r\n");
    for (volatile uint32_t i = 0; i < 2000000u; i++) {
        __asm volatile("");
    }
    SCB->AIRCR = SCB_AIRCR_VECTKEY | SCB_AIRCR_SYSRESETREQ;
    for (;;) {
        __asm volatile("wfi");
    }
}

/* Handlers provided by other modules. */
extern void PendSV_Handler(void);
extern void SysTick_Handler(void);
extern void USART1_IRQHandler(void);

/* Weak aliases: every named-but-unused slot points at Default_Handler. */
#define WEAK_HANDLER(name) \
    __attribute__((weak, alias("Default_Handler"))) void name(void)

WEAK_HANDLER(NMI_Handler);
WEAK_HANDLER(HardFault_Handler);
WEAK_HANDLER(MemManage_Handler);
WEAK_HANDLER(BusFault_Handler);
WEAK_HANDLER(UsageFault_Handler);
WEAK_HANDLER(SVC_Handler);
WEAK_HANDLER(DebugMon_Handler);
WEAK_HANDLER(WWDG_IRQHandler);
WEAK_HANDLER(PVD_IRQHandler);
WEAK_HANDLER(TAMPER_IRQHandler);
WEAK_HANDLER(RTC_IRQHandler);
WEAK_HANDLER(FLASH_IRQHandler);
WEAK_HANDLER(RCC_IRQHandler);
WEAK_HANDLER(EXTI0_IRQHandler);
WEAK_HANDLER(EXTI1_IRQHandler);
WEAK_HANDLER(EXTI2_IRQHandler);
WEAK_HANDLER(EXTI3_IRQHandler);
WEAK_HANDLER(EXTI4_IRQHandler);
WEAK_HANDLER(DMA1_Channel1_IRQHandler);
WEAK_HANDLER(DMA1_Channel2_IRQHandler);
WEAK_HANDLER(DMA1_Channel3_IRQHandler);
WEAK_HANDLER(DMA1_Channel4_IRQHandler);
WEAK_HANDLER(DMA1_Channel5_IRQHandler);
WEAK_HANDLER(DMA1_Channel6_IRQHandler);
WEAK_HANDLER(DMA1_Channel7_IRQHandler);
WEAK_HANDLER(ADC_IRQHandler);
WEAK_HANDLER(CAN1_TX_IRQHandler);
WEAK_HANDLER(CAN1_RX0_IRQHandler);
WEAK_HANDLER(CAN1_RX1_IRQHandler);
WEAK_HANDLER(CAN1_SCE_IRQHandler);
WEAK_HANDLER(EXTI9_5_IRQHandler);
WEAK_HANDLER(TIM1_BRK_TIM9_IRQHandler);
WEAK_HANDLER(TIM1_UP_TIM10_IRQHandler);
WEAK_HANDLER(TIM1_TRG_COM_TIM11_IRQHandler);
WEAK_HANDLER(TIM1_CC_IRQHandler);
WEAK_HANDLER(TIM2_IRQHandler);
WEAK_HANDLER(TIM3_IRQHandler);
WEAK_HANDLER(TIM4_IRQHandler);
WEAK_HANDLER(I2C1_EV_IRQHandler);
WEAK_HANDLER(I2C1_ER_IRQHandler);
WEAK_HANDLER(I2C2_EV_IRQHandler);
WEAK_HANDLER(I2C2_ER_IRQHandler);
WEAK_HANDLER(SPI1_IRQHandler);
WEAK_HANDLER(SPI2_IRQHandler);
WEAK_HANDLER(USART2_IRQHandler);
WEAK_HANDLER(USART3_IRQHandler);
WEAK_HANDLER(EXTI15_10_IRQHandler);
WEAK_HANDLER(RTC_Alarm_IRQHandler);
WEAK_HANDLER(OTG_FS_WKUP_IRQHandler);

/* Vector table: order is hardware-defined. Index 16+irq. IRQ37=USART1. */
__attribute__((section(".isr_vector"), used))
const void *vector_table[] = {
    &_estack,                          /* 0  initial MSP */
    (const void *)Reset_Handler,       /* 1  Reset */
    (const void *)NMI_Handler,         /* 2  NMI */
    (const void *)HardFault_Handler,   /* 3  HardFault */
    (const void *)MemManage_Handler,   /* 4  MemManage */
    (const void *)BusFault_Handler,    /* 5  BusFault */
    (const void *)UsageFault_Handler,  /* 6  UsageFault */
    0, 0, 0, 0,                        /* 7-10 reserved */
    (const void *)SVC_Handler,         /* 11 SVCall */
    (const void *)DebugMon_Handler,    /* 12 DebugMon */
    0,                                 /* 13 reserved */
    (const void *)PendSV_Handler,      /* 14 PendSV */
    (const void *)SysTick_Handler,     /* 15 SysTick */
    /* IRQ0..42 */
    (const void *)WWDG_IRQHandler,              /* 0  */
    (const void *)PVD_IRQHandler,               /* 1  */
    (const void *)TAMPER_IRQHandler,            /* 2  */
    (const void *)RTC_IRQHandler,               /* 3  */
    (const void *)FLASH_IRQHandler,             /* 4  */
    (const void *)RCC_IRQHandler,               /* 5  */
    (const void *)EXTI0_IRQHandler,             /* 6  */
    (const void *)EXTI1_IRQHandler,             /* 7  */
    (const void *)EXTI2_IRQHandler,             /* 8  */
    (const void *)EXTI3_IRQHandler,             /* 9  */
    (const void *)EXTI4_IRQHandler,             /* 10 */
    (const void *)DMA1_Channel1_IRQHandler,     /* 11 */
    (const void *)DMA1_Channel2_IRQHandler,     /* 12 */
    (const void *)DMA1_Channel3_IRQHandler,     /* 13 */
    (const void *)DMA1_Channel4_IRQHandler,     /* 14 */
    (const void *)DMA1_Channel5_IRQHandler,     /* 15 */
    (const void *)DMA1_Channel6_IRQHandler,     /* 16 */
    (const void *)DMA1_Channel7_IRQHandler,     /* 17 */
    (const void *)ADC_IRQHandler,               /* 18 */
    (const void *)CAN1_TX_IRQHandler,           /* 19 */
    (const void *)CAN1_RX0_IRQHandler,          /* 20 */
    (const void *)CAN1_RX1_IRQHandler,          /* 21 */
    (const void *)CAN1_SCE_IRQHandler,          /* 22 */
    (const void *)EXTI9_5_IRQHandler,           /* 23 */
    (const void *)TIM1_BRK_TIM9_IRQHandler,         /* 24 */
    (const void *)TIM1_UP_TIM10_IRQHandler,         /* 25 */
    (const void *)TIM1_TRG_COM_TIM11_IRQHandler,    /* 26 */
    (const void *)TIM1_CC_IRQHandler,           /* 27 */
    (const void *)TIM2_IRQHandler,              /* 28 */
    (const void *)TIM3_IRQHandler,              /* 29 */
    (const void *)TIM4_IRQHandler,              /* 30 */
    (const void *)I2C1_EV_IRQHandler,           /* 31 */
    (const void *)I2C1_ER_IRQHandler,           /* 32 */
    (const void *)I2C2_EV_IRQHandler,           /* 33 */
    (const void *)I2C2_ER_IRQHandler,           /* 34 */
    (const void *)SPI1_IRQHandler,              /* 35 */
    (const void *)SPI2_IRQHandler,              /* 36 */
    (const void *)USART1_IRQHandler,            /* 37 */
    (const void *)USART2_IRQHandler,            /* 38 */
    (const void *)USART3_IRQHandler,            /* 39 */
    (const void *)EXTI15_10_IRQHandler,         /* 40 */
    (const void *)RTC_Alarm_IRQHandler,         /* 41 */
    (const void *)OTG_FS_WKUP_IRQHandler,       /* 42 */
    /* IRQ43..81: F407 has more peripherals; none are used by PillOS,
     * so every slot safely points at the fault handler. */
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
};
