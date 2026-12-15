/*
 * PillOS board support + newlib glue (STM32F407)
 *
 * Clock tree: HSE 8 MHz (Discovery crystal) -> PLL (M=8, N=336, P=2)
 * = 168 MHz SYSCLK. AHB = 168 MHz, APB1 = 42 MHz, APB2 = 84 MHz.
 * Flash: 5 wait states + prefetch + I/D cache, as required at 168 MHz.
 * If the crystal never starts we fall back to the internal 16 MHz HSI
 * (dividers still at reset /1, APB2 = 16 MHz) so the board still boots
 * and talks over UART.
 */
#include "board.h"
#include "stm32f407_regs.h"

#include <stddef.h>
#include <sys/stat.h>
#include <errno.h>

uint32_t SystemCoreClock = 16000000u;
uint32_t APB2Clock = 16000000u;

#define HSE_TIMEOUT_LOOPS 100000u

void board_led_write(int on)
{
    /* Discovery LD4 on PD12 is wired active-high. */
    gpio_write_pin(GPIOD, 12, on ? 1 : 0);
}

void board_led_on(void)  { board_led_write(1); }
void board_led_off(void) { board_led_write(0); }
void board_led_toggle(void)
{
    GPIOD->ODR ^= (1u << 12);
}

void board_reset(void)
{
    SCB->AIRCR = SCB_AIRCR_VECTKEY | SCB_AIRCR_SYSRESETREQ;
    for (;;) { /* never reached in practice */ }
}

void board_init(void)
{
    /* GPIO clocks first so the LED is usable immediately. */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN |
                    RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIODEN;

    /* PD12: push-pull output, default low. */
    gpio_set_mode(GPIOD, 12, GPIO_MODE_OUTPUT);
    GPIOD->OTYPER &= ~(1u << 12);
    board_led_off();

    /* --- Try HSE crystal ------------------------------------------- */
    RCC->CR |= RCC_CR_HSEON;
    uint32_t wait = HSE_TIMEOUT_LOOPS;
    while ((RCC->CR & RCC_CR_HSERDY) == 0u && wait > 0u) {
        wait--;
    }

    if ((RCC->CR & RCC_CR_HSERDY) == 0u) {
        /* No crystal: stay on HSI 16 MHz (reset dividers are /1). */
        SystemCoreClock = 16000000u;
        APB2Clock = 16000000u;
        return;
    }

    /* --- 168 MHz via PLL ------------------------------------------- */
    FLASHREG_ACR = FLASH_ACR_LATENCY_5 | FLASH_ACR_PRFTEN |
                   FLASH_ACR_ICEN | FLASH_ACR_DCEN;

    RCC->PLLCFGR = RCC_PLLCFGR_PLLSRC_HSE | RCC_PLLCFGR_PLLM_8 |
                   RCC_PLLCFGR_PLLN_336 | RCC_PLLCFGR_PLLP_DIV2 |
                   RCC_PLLCFGR_PLLQ_7;

    RCC->CFGR &= ~(RCC_CFGR_HPRE_DIV1 | (7u << 10) | (7u << 13));
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2;

    RCC->CR |= RCC_CR_PLLON;
    wait = HSE_TIMEOUT_LOOPS;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0u && wait > 0u) {
        wait--;
    }
    if ((RCC->CR & RCC_CR_PLLRDY) == 0u) {
        SystemCoreClock = 16000000u; /* PLL refused: HSI fallback */
        APB2Clock = 16000000u;
        return;
    }

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW_MASK) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & (3u << 2)) != (2u << 2)) {
        /* wait until SWS (CFGR bits 3:2) reports PLL as system clock */
    }
    SystemCoreClock = 168000000u;
    APB2Clock = 84000000u;
}

/* ------------------------------------------------------------------ */
/* Minimal newlib syscall stubs (printf over UART; _write in uart.c)  */
/* ------------------------------------------------------------------ */

extern char _ebss[];
extern char _estack[];

static char *heap_ptr;

void *_sbrk(int incr)
{
    if (heap_ptr == NULL) {
        heap_ptr = _ebss;
    }
    char *prev = heap_ptr;
    /* Keep at least 4 KiB of RAM free below the initial stack top.
     * Integer arithmetic avoids bogus -Warray-bounds on linker symbols. */
    uintptr_t limit = (uintptr_t)_estack - 4096u;
    if ((uintptr_t)(heap_ptr + incr) > limit) {
        return (void *)-1;
    }
    heap_ptr += incr;
    return prev;
}

int _close(int fd)               { (void)fd; return -1; }
int _fstat(int fd, struct stat *st)
{
    (void)fd;
    if (st == NULL) { errno = EINVAL; return -1; }
    st->st_mode = S_IFCHR;
    return 0;
}
int _isatty(int fd)              { (void)fd; return 1; }
int _lseek(int fd, int off, int whence)
{
    (void)fd; (void)off; (void)whence; return 0;
}
int _read(int fd, char *buf, int len)
{
    (void)fd; (void)buf; (void)len; errno = EIO; return -1;
}
int _kill(int pid, int sig)      { (void)pid; (void)sig; errno = EINVAL; return -1; }
int _getpid(void)                { return 1; }
void _exit(int status)           { (void)status; for (;;) { __asm volatile("wfi"); } }
