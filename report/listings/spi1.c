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
