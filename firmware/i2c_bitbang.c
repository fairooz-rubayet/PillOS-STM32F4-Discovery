/*
 * PillOS bit-banged I2C (STM32F4) - PB6 = SCL, PB7 = SDA
 * Open-drain pins: drive low to pull down, release to let pull-ups rise.
 * Change the port/pins here if your OLED is wired elsewhere.
 */
#include "i2c_bitbang.h"
#include "stm32f407_regs.h"

#define I2C_PORT  GPIOB
#define SCL_PIN   6u
#define SDA_PIN   7u

/* F4 GPIO has no BRR register: BSRR upper half resets pins. */
static void scl_low(void)  { I2C_PORT->BSRR = (1u << (SCL_PIN + 16u)); }
static void scl_high(void) { I2C_PORT->BSRR = (1u << SCL_PIN); }
static void sda_low(void)  { I2C_PORT->BSRR = (1u << (SDA_PIN + 16u)); }
static void sda_high(void) { I2C_PORT->BSRR = (1u << SDA_PIN); }

static void i2c_delay(void)
{
    /* ~1-2 us at 168 MHz (loop count scaled from the F103 original). */
    volatile uint32_t n = 84u;
    while (n > 0u) {
        n--;
    }
}

void i2c_init(void)
{
    /* Open-drain outputs (MODER=output, OTYPER=1) for both pins. */
    gpio_set_mode(I2C_PORT, SCL_PIN, GPIO_MODE_OUTPUT);
    gpio_set_mode(I2C_PORT, SDA_PIN, GPIO_MODE_OUTPUT);
    I2C_PORT->OTYPER |= (1u << SCL_PIN) | (1u << SDA_PIN);
    scl_high();
    sda_high();
    i2c_delay();
}

void i2c_start(void)
{
    sda_high();
    scl_high();
    i2c_delay();
    sda_low();
    i2c_delay();
    scl_low();
}

void i2c_stop(void)
{
    sda_low();
    scl_high();
    i2c_delay();
    sda_high();
    i2c_delay();
}

/* Clock out one byte MSB-first, then read the ACK bit. 1 = ACKed. */
int i2c_write_byte(uint8_t byte)
{
    for (int i = 7; i >= 0; i--) {
        if ((byte & (uint8_t)(1u << (uint32_t)i)) != 0u) {
            sda_high();
        } else {
            sda_low();
        }
        i2c_delay();
        scl_high();
        i2c_delay();
        scl_low();
    }
    sda_high();
    i2c_delay();
    scl_high();
    i2c_delay();
    int ack = ((I2C_PORT->IDR & (1u << SDA_PIN)) == 0u) ? 1 : 0;
    scl_low();
    return ack;
}

int i2c_write(const uint8_t *data, uint32_t len)
{
    i2c_start();
    int ok = 1;
    for (uint32_t i = 0; i < len; i++) {
        if (!i2c_write_byte(data[i])) {
            ok = 0;
            break;
        }
    }
    i2c_stop();
    return ok;
}
