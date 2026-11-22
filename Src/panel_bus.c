#include "panel_bus.h"

#include "board_config.h"
#include "gpio.h"
#include "spi1.h"

void PanelBus_Reset(bool high)
{
    Gpio_Write(TFT_RESET_PORT, TFT_RESET_PIN, high);
}

void PanelBus_Begin(void)
{
    Gpio_Write(TFT_DC_PORT, TFT_DC_PIN, false);
    Gpio_Write(TFT_CS_PORT, TFT_CS_PIN, false);
}

bool PanelBus_SelectData(void)
{
    if (!SPI1_Flush()) {
        return false;
    }

    Gpio_Write(TFT_DC_PORT, TFT_DC_PIN, true);
    return true;
}

bool PanelBus_WriteByte(uint8_t value)
{
    return SPI1_WriteByte(value);
}

bool PanelBus_Write(const uint8_t *bytes, size_t count)
{
    return SPI1_Write(bytes, count);
}

bool PanelBus_WriteColorRepeat(uint16_t color, uint32_t count)
{
    return SPI1_WriteColorRepeat(color, count);
}

bool PanelBus_WritePixels(const uint16_t *pixels, uint32_t count)
{
    return SPI1_WritePixels(pixels, count);
}

bool PanelBus_End(bool written)
{
    const bool complete = written && SPI1_Flush();
    Gpio_Write(TFT_CS_PORT, TFT_CS_PIN, true);
    if (!complete) {
        SPI1_Abort();
    }
    return complete;
}
