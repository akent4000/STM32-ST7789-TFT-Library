#include "spi1.h"

#include "board_config.h"
#include "gpio.h"
#include "timebase.h"

static uint32_t spi_config;
static uint32_t spi_hz;

void SPI1_Abort(void)
{
    RCC_APB2RSTR |= RCC_SPI1RST;
    RCC_APB2RSTR &= ~RCC_SPI1RST;
    SPI1_CR1 = spi_config;
    SPI1_CR1 = spi_config | SPI_CR1_SPE;
}

bool SPI1_Init(uint32_t peripheral_hz, uint16_t divisor, uint8_t mode)
{
    if (divisor < 2u || divisor > 256u || (divisor & (divisor - 1u)) != 0u ||
        mode > 3u || peripheral_hz < divisor) {
        return false;
    }

    uint32_t br = 0u;
    for (uint16_t remaining = divisor; remaining > 2u; remaining >>= 1u) {
        ++br;
    }

    RCC_APB2ENR |= RCC_SPI1EN;
    (void)RCC_APB2ENR;

    /* Single-line transmit uses MOSI and leaves PA6 free. No RX data or OVR. */
    spi_config = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI |
                 SPI_CR1_BIDIMODE | SPI_CR1_BIDIOE | (br << SPI_CR1_BR_SHIFT);
    spi_config |= mode & 1u ? SPI_CR1_CPHA : 0u;
    spi_config |= mode & 2u ? SPI_CR1_CPOL : 0u;
    spi_hz = peripheral_hz / divisor;
    SPI1_Abort();

    /* PA5/PA7 are the SPI1 reset mapping. AFIO and SWD remain untouched. */
    Gpio_SetOutput(TFT_SCK_PORT, TFT_SCK_PIN, GPIO_ALTERNATE_OUTPUT_10MHZ);
    Gpio_SetOutput(TFT_MOSI_PORT, TFT_MOSI_PIN, GPIO_ALTERNATE_OUTPUT_10MHZ);
    return true;
}

uint32_t SPI1_GetHz(void)
{
    return spi_hz;
}

static bool wait_for_status(uint32_t mask, uint32_t expected)
{
    const uint32_t start = Timebase_NowMs();
    for (;;) {
        const uint32_t status = SPI1_SR;
        if ((status & SPI_SR_MODF) != 0u) {
            return false;
        }
        if ((status & mask) == expected) {
            return true;
        }
        if (Timebase_NowMs() - start >= BOARD_SPI_TIMEOUT_MS) {
            return false;
        }
    }
}

bool SPI1_WriteByte(uint8_t value)
{
    const uint32_t status = SPI1_SR;
    if ((status & SPI_SR_MODF) != 0u ||
        ((status & SPI_SR_TXE) == 0u && !wait_for_status(SPI_SR_TXE, SPI_SR_TXE))) {
        return false;
    }
    SPI1_DR = value;
    return true;
}

bool SPI1_Write(const uint8_t *bytes, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        if (!SPI1_WriteByte(bytes[i])) {
            return false;
        }
    }
    return true;
}

static inline bool write_color(uint16_t color)
{
    return SPI1_WriteByte((uint8_t)(color >> 8)) && SPI1_WriteByte((uint8_t)color);
}

bool SPI1_WriteColorRepeat(uint16_t color, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i) {
        if (!write_color(color)) {
            return false;
        }
    }
    return true;
}

bool SPI1_WritePixels(const uint16_t *pixels, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i) {
        if (!write_color(pixels[i])) {
            return false;
        }
    }
    return true;
}

bool SPI1_Flush(void)
{
    return wait_for_status(SPI_SR_TXE, SPI_SR_TXE) && wait_for_status(SPI_SR_BSY, 0u);
}
