/*
 * PillOS USART1 driver (STM32F4) - PA9 = TX, PA10 = RX
 * TX: polling. RX: interrupt + ring buffer. printf via _write().
 * Discovery note: the onboard ST-LINK VCOM lands on a different USART
 * on some revisions, so PillOS uses PA9/PA10 with a plain USB-TTL
 * adapter (or any board where PA9/PA10 reach your terminal). Reliable
 * on every F407 variant, documented in the README.
 */
#include "uart.h"
#include "board.h"
#include "config.h"
#include "ringbuf.h"
#include "stm32f407_regs.h"

static ringbuf_t rx_ring;
static uint8_t rx_storage[CONFIG_UART_RX_BUF_SIZE];

static void nvic_enable_irq(uint32_t irq, uint32_t prio)
{
    NVIC_IPR(irq) = (uint8_t)(prio << 4);
    NVIC_ISER(irq) |= (1u << (irq % 32u));
}

void uart_init(uint32_t baud)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;

    /* PA9/PA10: alternate function 7 (USART1). PA10 gets a pull-up. */
    gpio_set_mode(GPIOA, 9, GPIO_MODE_AF);
    gpio_set_af(GPIOA, 9, GPIO_AF_USART1);
    gpio_set_mode(GPIOA, 10, GPIO_MODE_AF);
    gpio_set_af(GPIOA, 10, GPIO_AF_USART1);
    GPIOA->PUPDR = (GPIOA->PUPDR & ~(3u << 20)) | (GPIO_PUPDR_PULLUP << 20);

    ringbuf_init(&rx_ring, rx_storage, CONFIG_UART_RX_BUF_SIZE);

    /* BRR from the APB2 clock (84 MHz in PLL mode, 16 MHz on HSI). */
    USART1->BRR = (APB2Clock + baud / 2u) / baud;

    USART1->CR2 = 0;
    USART1->CR3 = 0;
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;

    nvic_enable_irq(IRQ_USART1, 5);
}

void USART1_IRQHandler(void)
{
    if ((USART1->SR & USART_SR_RXNE) != 0u) {
        uint8_t byte = (uint8_t)(USART1->DR & 0xFFu);
        (void)ringbuf_push(&rx_ring, byte); /* drop on overrun, by design */
    }
}

void uart_putc(char c)
{
    while ((USART1->SR & USART_SR_TXE) == 0u) {
        /* spin until TX data register empty */
    }
    USART1->DR = (uint32_t)(uint8_t)c;
}

void uart_puts(const char *s)
{
    while (*s != '\0') {
        uart_putc(*s++);
    }
}

int uart_getc_nowait(void)
{
    return ringbuf_pop(&rx_ring);
}

int uart_getc_blocking(void)
{
    int c;
    while ((c = uart_getc_nowait()) < 0) {
        /* spin */
    }
    return c;
}

uint32_t uart_rx_pending(void)
{
    return ringbuf_count(&rx_ring);
}

/* newlib write(): UART console. Expands \n to \r\n for terminals. */
int _write(int fd, const char *buf, int len)
{
    (void)fd;
    for (int i = 0; i < len; i++) {
        if (buf[i] == '\n') {
            uart_putc('\r');
        }
        uart_putc(buf[i]);
    }
    return len;
}
