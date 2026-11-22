#include "board.h"

#include "board_config.h"
#include "clock.h"
#include "gpio.h"
#include "spi1.h"
#include "timebase.h"

bool Board_Init(void)
{
    if (!Clock_Init()) {
        return false;
    }

    RCC_APB2ENR |= RCC_IOPAEN | RCC_IOPBEN;
    (void)RCC_APB2ENR;

    /* Load output levels before enabling the output drivers. */
    Gpio_Write(TFT_CS_PORT, TFT_CS_PIN, true);
    Gpio_Write(TFT_DC_PORT, TFT_DC_PIN, false);
    Gpio_Write(TFT_RESET_PORT, TFT_RESET_PIN, true);
    Gpio_SetOutput(TFT_CS_PORT, TFT_CS_PIN, GPIO_OUTPUT_2MHZ);
    Gpio_SetOutput(TFT_DC_PORT, TFT_DC_PIN, GPIO_OUTPUT_2MHZ);
    Gpio_SetOutput(TFT_RESET_PORT, TFT_RESET_PIN, GPIO_OUTPUT_2MHZ);
    return Timebase_Init(Clock_CoreHz()) && SPI1_Init(Clock_Pclk2Hz(), BOARD_SPI_DIVISOR, BOARD_SPI_MODE);
}
