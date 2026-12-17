#include "gpio.h"

#include "stm32f103_regs.h"

void Gpio_SetOutput(uint32_t port, uint8_t pin, GpioOutputMode mode)
{
    volatile uint32_t *const config = pin < 8u ? &GPIO_CRL(port) : &GPIO_CRH(port);
    const unsigned shift = 4u * (pin & 7u);
    *config = (*config & ~(0x0fu << shift)) | ((uint32_t)mode << shift);
}

void Gpio_Write(uint32_t port, uint8_t pin, bool high)
{
    GPIO_BSRR(port) = 1u << (high ? pin : pin + 16u);
}
