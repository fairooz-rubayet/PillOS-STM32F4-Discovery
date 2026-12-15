/*
 * PillOS board support - STM32F407G-Discovery (STM32F407VG)
 *   - HSE crystal (8 MHz) -> PLL -> 168 MHz core clock
 *   - PD12 green LED (Discovery LD4)
 *   - newlib syscall stubs (_sbrk etc.)
 */
#ifndef PILLOS_BOARD_H
#define PILLOS_BOARD_H

#include <stdint.h>

/* Core clock in Hz after board_init(): 168000000, or 16000000 if the
 * external crystal is missing and we fall back to HSI. */
extern uint32_t SystemCoreClock;

/* APB2 (USART1) clock in Hz. On F4 APB2 is SYSCLK/2 in PLL mode. */
extern uint32_t APB2Clock;

/* Configure clocks (168 MHz), flash latency/caches, and the PD12 LED. */
void board_init(void);

/* Discovery LD4 (PD12, green) helpers. Active-high on this board. */
void board_led_on(void);
void board_led_off(void);
void board_led_toggle(void);
void board_led_write(int on);

/* Reboot the chip via SCB AIRCR SYSRESETREQ. */
void board_reset(void);

#endif /* PILLOS_BOARD_H */
