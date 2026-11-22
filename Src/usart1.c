#include "usart1.h"

#include "gpio.h"
#include "stm32f103_regs.h"
#include "timebase.h"

enum {
    BAUD = 38400,
    USART1_IRQ = 37,
    RX_CAPACITY = 512
};

/* The ISR owns write_index. Foreground code owns read_index. */
static volatile uint8_t rx[RX_CAPACITY];
static volatile unsigned write_index;
static volatile unsigned read_index;

void USART1_Init(uint32_t apb2_hz)
{
    RCC_APB2ENR |= RCC_USART1EN;
    RCC_APB2RSTR |= RCC_USART1RST;
    RCC_APB2RSTR &= ~RCC_USART1RST;

    Gpio_SetInputPullUp(GPIOA_BASE, 10u);
    Gpio_SetOutput(GPIOA_BASE, 9u, GPIO_ALTERNATE_OUTPUT_10MHZ);
    USART1_BRR = (apb2_hz + BAUD / 2u) / BAUD;
    USART1_CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
    NVIC_ISER(USART1_IRQ / 32u) = 1u << (USART1_IRQ % 32u);
}

void USART1_IRQHandler(void)
{
    const uint32_t status = USART1_SR;
    if ((status & (USART_SR_RXNE | USART_SR_ERRORS)) != 0u) {
        const uint8_t byte = (uint8_t)USART1_DR;
        const unsigned next = (write_index + 1u) % RX_CAPACITY;
        if (next != read_index) {
            /* A zero byte invalidates the current packet after a line error. */
            rx[write_index] = (status & USART_SR_ERRORS) == 0u ? byte : 0u;
            write_index = next;
        }
    }
}

bool USART1_Read(uint8_t *byte)
{
    if (read_index == write_index) {
        return false;
    }
    *byte = rx[read_index];
    read_index = (read_index + 1u) % RX_CAPACITY;
    return true;
}

void USART1_Write(uint8_t byte)
{
    const uint32_t start = Timebase_NowMs();
    while ((USART1_SR & USART_SR_TXE) == 0u) {
        if (Timebase_NowMs() - start >= 5u) {
            return;
        }
    }
    USART1_DR = byte;
}
