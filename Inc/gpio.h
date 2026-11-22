#ifndef GPIO_H
#define GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    GPIO_OUTPUT_2MHZ = 0x2u,
    GPIO_ALTERNATE_OUTPUT_10MHZ = 0x9u,
    GPIO_ALTERNATE_OUTPUT_50MHZ = 0xbu,
} GpioOutputMode;

void Gpio_SetOutput(uint32_t port, uint8_t pin, GpioOutputMode mode);
void Gpio_SetInputPullUp(uint32_t port, uint8_t pin);
void Gpio_Write(uint32_t port, uint8_t pin, bool high);

#endif
