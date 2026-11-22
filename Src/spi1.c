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

#if BOARD_SPI_DMA
    RCC_AHBENR |= RCC_DMA1EN;
    (void)RCC_AHBENR;
#endif

    /* PA5/PA7 are the SPI1 reset mapping. AFIO and SWD remain untouched. */
    const GpioOutputMode speed = spi_hz > 10000000u ?
        GPIO_ALTERNATE_OUTPUT_50MHZ : GPIO_ALTERNATE_OUTPUT_10MHZ;
    Gpio_SetOutput(TFT_SCK_PORT, TFT_SCK_PIN, speed);
    Gpio_SetOutput(TFT_MOSI_PORT, TFT_MOSI_PIN, speed);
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

#if BOARD_SPI_DMA
/* Keep the byte path for individual pixels and other small primitives. */
#define SPI_DMA_MIN_PIXELS 32u

static bool write_dma_chunk(const uint16_t *pixels, uint16_t count, bool increment)
{
    /* A DMA chunk can run much longer than the per-byte SPI timeout. */
    const uint32_t timeout_ms = ((uint32_t)count * 16000u + spi_hz - 1u) / spi_hz +
                                BOARD_SPI_TIMEOUT_MS;
    const uint32_t config = DMA_CCR_DIR | DMA_CCR_PSIZE_16 | DMA_CCR_MSIZE_16 |
                            (increment ? DMA_CCR_MINC : 0u);

    DMA1_IFCR = DMA_IFCR_CGIF3;
    DMA1_CPAR3 = (uint32_t)(uintptr_t)&SPI1_DR;
    DMA1_CMAR3 = (uint32_t)(uintptr_t)pixels;
    DMA1_CNDTR3 = count;
    const uint32_t start = Timebase_NowMs();
    __asm__ volatile ("dmb" ::: "memory");
    DMA1_CCR3 = config | DMA_CCR_EN;
    SPI1_CR2 |= SPI_CR2_TXDMAEN;

    uint32_t status;
    do {
        status = DMA1_ISR;
    } while ((status & (DMA_ISR_TCIF3 | DMA_ISR_TEIF3)) == 0u &&
             (SPI1_SR & SPI_SR_MODF) == 0u && Timebase_NowMs() - start < timeout_ms);

    SPI1_CR2 &= ~SPI_CR2_TXDMAEN;
    DMA1_CCR3 = 0u;
    DMA1_IFCR = DMA_IFCR_CGIF3;
    return (status & (DMA_ISR_TCIF3 | DMA_ISR_TEIF3)) == DMA_ISR_TCIF3;
}

static bool write_pixels_dma(const uint16_t *pixels, uint32_t count, bool increment)
{
    if (!SPI1_Flush()) {
        return false;
    }
    /* SPI is MSB-first. A halfword transfers RGB565 high byte first. */
    SPI1_CR1 = spi_config;
    const uint32_t pixel_config = spi_config | SPI_CR1_DFF;
    SPI1_CR1 = pixel_config;
    SPI1_CR1 = pixel_config | SPI_CR1_SPE;

    while (count != 0u) {
        const uint16_t chunk = count > UINT16_MAX ? UINT16_MAX : (uint16_t)count;
        if (!write_dma_chunk(pixels, chunk, increment)) {
            SPI1_Abort();
            return false;
        }
        if (increment) {
            pixels += chunk;
        }
        count -= chunk;
    }

    /* DMA completion only means the last halfword has reached SPI_DR. */
    if (!SPI1_Flush()) {
        SPI1_Abort();
        return false;
    }
    SPI1_CR1 = pixel_config;
    SPI1_CR1 = spi_config;
    SPI1_CR1 = spi_config | SPI_CR1_SPE;
    return true;
}
#endif

bool SPI1_WriteColorRepeat(uint16_t color, uint32_t count)
{
#if BOARD_SPI_DMA
    if (count >= SPI_DMA_MIN_PIXELS) {
        return write_pixels_dma(&color, count, false);
    }
#endif
    for (uint32_t i = 0; i < count; ++i) {
        if (!write_color(color)) {
            return false;
        }
    }
    return true;
}

bool SPI1_WritePixels(const uint16_t *pixels, uint32_t count)
{
#if BOARD_SPI_DMA
    if (count >= SPI_DMA_MIN_PIXELS) {
        return write_pixels_dma(pixels, count, true);
    }
#endif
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
