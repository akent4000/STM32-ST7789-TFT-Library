#include "gpio.h"

#include "stm32f103_regs.h"

static void configure_pin(uint32_t port, uint8_t pin, uint32_t mode)
{
    volatile uint32_t *const config = pin < 8u ? &GPIO_CRL(port) : &GPIO_CRH(port);
    const unsigned shift = 4u * (pin & 7u);
    *config = (*config & ~(0x0fu << shift)) | (mode << shift);
}

void Gpio_SetOutput(uint32_t port, uint8_t pin, GpioOutputMode mode)
{
    configure_pin(port, pin, (uint32_t)mode);
}

void Gpio_SetInputPullUp(uint32_t port, uint8_t pin)
{
    Gpio_Write(port, pin, true);
    configure_pin(port, pin, 0x8u);
}

void Gpio_Write(uint32_t port, uint8_t pin, bool high)
{
    GPIO_BSRR(port) = 1u << (high ? pin : pin + 16u);
}
