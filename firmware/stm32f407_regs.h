/*
 * PillOS - minimal STM32F407 register map
 *
 * Just enough of the Cortex-M4 core and STM32F4 peripherals for PillOS.
 * No CMSIS/STM32Cube dependency: plain arm-none-eabi-gcc builds this.
 * (F4 layout differs from F1: RCC has PLLCFGR at 0x04, GPIO uses
 * MODER/OTYPER/PUPDR/AFR registers, clocks hang off AHB1/APB2 enables.)
 */
#ifndef PILLOS_STM32F407_REGS_H
#define PILLOS_STM32F407_REGS_H

#include <stdint.h>

/* --- Core peripheral addresses ------------------------------------------ */
#define SCB_BASE     0xE000ED00u
#define NVIC_BASE    0xE000E100u
#define SYSTICK_BASE 0xE000E010u

#define RCC_BASE       0x40023800u
#define FLASHREG_BASE  0x40023C00u
#define GPIOA_BASE     0x40020000u
#define GPIOB_BASE     0x40020400u
#define GPIOC_BASE     0x40020800u
#define GPIOD_BASE     0x40020C00u
#define USART1_BASE    0x40011000u

/* --- Cortex-M4 SCB (same layout as M3 for the bits we use) -------------- */
typedef struct {
    volatile uint32_t CPUID;
    volatile uint32_t ICSR;
    volatile uint32_t VTOR;
    volatile uint32_t AIRCR;
    volatile uint32_t SCR;
    volatile uint32_t CCR;
    volatile uint32_t SHPR1;   /* 0x18 */
    volatile uint32_t SHPR2;   /* 0x1C: byte2=PendSV, byte3=SysTick prio */
    volatile uint32_t SHPR3;
} SCB_Type;
#define SCB ((SCB_Type *)SCB_BASE)

#define SCB_ICSR_PENDSVSET      (1u << 28)
#define SCB_AIRCR_VECTKEY       (0x05FAu << 16)
#define SCB_AIRCR_SYSRESETREQ   (1u << 2)

/* --- SysTick ------------------------------------------------------------ */
typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t LOAD;
    volatile uint32_t VAL;
    volatile uint32_t CALIB;
} SysTick_Type;
#define SYSTICK ((SysTick_Type *)SYSTICK_BASE)

#define SYSTICK_CTRL_ENABLE     (1u << 0)
#define SYSTICK_CTRL_TICKINT    (1u << 1)
#define SYSTICK_CTRL_CLKSOURCE  (1u << 2)

/* --- NVIC ---------------------------------------------------------------- */
#define NVIC_ISER(irq)      (*(volatile uint32_t *)(NVIC_BASE + 0x00u + ((uint32_t)(irq) / 32u) * 4u))
#define NVIC_IPR(irq)       (*(volatile uint8_t  *)(NVIC_BASE + 0x300u + (uint32_t)(irq)))

/* --- RCC (F4 offsets!) --------------------------------------------------- */
typedef struct {
    volatile uint32_t CR;        /* 0x00 */
    volatile uint32_t PLLCFGR;   /* 0x04 */
    volatile uint32_t CFGR;      /* 0x08 */
    volatile uint32_t CIR;       /* 0x0C */
    volatile uint32_t AHB1RSTR;  /* 0x10 */
    volatile uint32_t AHB2RSTR;  /* 0x14 */
    volatile uint32_t AHB3RSTR;  /* 0x18 */
    volatile uint32_t _res0;     /* 0x1C */
    volatile uint32_t APB1RSTR;  /* 0x20 */
    volatile uint32_t APB2RSTR;  /* 0x24 */
    volatile uint32_t _res1[2];  /* 0x28, 0x2C */
    volatile uint32_t AHB1ENR;   /* 0x30 */
    volatile uint32_t AHB2ENR;   /* 0x34 */
    volatile uint32_t AHB3ENR;   /* 0x38 */
    volatile uint32_t _res2;     /* 0x3C */
    volatile uint32_t APB1ENR;   /* 0x40 */
    volatile uint32_t APB2ENR;   /* 0x44 */
} RCC_Type;
#define RCC ((RCC_Type *)RCC_BASE)

#define RCC_CR_HSEON    (1u << 16)
#define RCC_CR_HSERDY   (1u << 17)
#define RCC_CR_PLLON    (1u << 24)
#define RCC_CR_PLLRDY   (1u << 25)

#define RCC_PLLCFGR_PLLSRC_HSE (1u << 22)
#define RCC_PLLCFGR_PLLM_8     (8u << 0)          /* 8 MHz HSE / 8 = 1 MHz ref */
#define RCC_PLLCFGR_PLLN_336   (336u << 6)        /* x336 -> 336 MHz VCO       */
#define RCC_PLLCFGR_PLLP_DIV2  (0u << 16)         /* /2 -> 168 MHz SYSCLK      */
#define RCC_PLLCFGR_PLLQ_7     (7u << 24)         /* /7 -> 48 MHz              */

#define RCC_CFGR_SW_MASK    (3u << 0)
#define RCC_CFGR_SW_PLL     (2u << 0)
#define RCC_CFGR_HPRE_DIV1  (0u << 4)
#define RCC_CFGR_PPRE1_DIV4 (4u << 10)            /* APB1 = 42 MHz (max 45) */
#define RCC_CFGR_PPRE2_DIV2 (4u << 13)            /* APB2 = 84 MHz (max 90) */

#define RCC_AHB1ENR_GPIOAEN   (1u << 0)
#define RCC_AHB1ENR_GPIOBEN   (1u << 1)
#define RCC_AHB1ENR_GPIOCEN   (1u << 2)
#define RCC_AHB1ENR_GPIODEN   (1u << 3)
#define RCC_APB2ENR_USART1EN  (1u << 4)

/* --- FLASH access control ------------------------------------------------ */
#define FLASHREG_ACR (*(volatile uint32_t *)FLASHREG_BASE)
#define FLASH_ACR_LATENCY_5 (5u << 0)             /* 5 wait states @ 168 MHz */
#define FLASH_ACR_PRFTEN    (1u << 8)
#define FLASH_ACR_ICEN      (1u << 9)
#define FLASH_ACR_DCEN      (1u << 10)

/* --- GPIO (F4 style) ------------------------------------------------------ */
typedef struct {
    volatile uint32_t MODER;
    volatile uint32_t OTYPER;
    volatile uint32_t OSPEEDR;
    volatile uint32_t PUPDR;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t LCKR;
    volatile uint32_t AFR0;
    volatile uint32_t AFR1;
} GPIO_Type;
#define GPIOA ((GPIO_Type *)GPIOA_BASE)
#define GPIOB ((GPIO_Type *)GPIOB_BASE)
#define GPIOC ((GPIO_Type *)GPIOC_BASE)
#define GPIOD ((GPIO_Type *)GPIOD_BASE)

#define GPIO_MODE_INPUT   0u
#define GPIO_MODE_OUTPUT  1u
#define GPIO_MODE_AF      2u
#define GPIO_MODE_ANALOG  3u
#define GPIO_PUPDR_PULLUP 1u
#define GPIO_AF_USART1    7u

static inline void gpio_set_mode(GPIO_Type *port, uint32_t pin, uint32_t mode)
{
    uint32_t shift = pin * 2u;
    port->MODER = (port->MODER & ~(3u << shift)) | (mode << shift);
}

static inline void gpio_set_af(GPIO_Type *port, uint32_t pin, uint32_t af)
{
    if (pin < 8u) {
        uint32_t shift = pin * 4u;
        port->AFR0 = (port->AFR0 & ~(0xFu << shift)) | (af << shift);
    } else {
        uint32_t shift = (pin - 8u) * 4u;
        port->AFR1 = (port->AFR1 & ~(0xFu << shift)) | (af << shift);
    }
}

static inline void gpio_write_pin(GPIO_Type *port, uint32_t pin, int high)
{
    if (high) {
        port->BSRR = (1u << pin);
    } else {
        port->BSRR = (1u << (pin + 16u));
    }
}

/* --- USART --------------------------------------------------------------- */
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} USART_Type;
#define USART1 ((USART_Type *)USART1_BASE)

#define USART_SR_TXE   (1u << 7)
#define USART_SR_RXNE  (1u << 5)
#define USART_CR1_RE   (1u << 2)
#define USART_CR1_TE   (1u << 3)
#define USART_CR1_RXNEIE (1u << 5)
#define USART_CR1_UE   (1u << 13)

#define IRQ_USART1 37

#endif /* PILLOS_STM32F407_REGS_H */
