static bool write_bounds(uint8_t command, uint16_t first, uint16_t last)
{
    const uint8_t data[] = {
        (uint8_t)(first >> 8), (uint8_t)first, (uint8_t)(last >> 8), (uint8_t)last
    };
    return write_command(command, data, sizeof data);
}

bool ST7789_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    window_pixels = 0u;
    if (!ready || x0 > x1 || y0 > y1 || x1 >= width || y1 >= height) {
        return false;
    }

    if (!write_bounds(CASET, x0 + orientation->x_offset, x1 + orientation->x_offset) ||
        !write_bounds(RASET, y0 + orientation->y_offset, y1 + orientation->y_offset)) {
        return false;
    }
    window_pixels = (uint32_t)(x1 - x0 + 1u) * (y1 - y0 + 1u);
    return true;
}

static bool write_pixels(uint16_t color, const uint16_t *pixels, uint32_t count)
{
    if (count == 0u || count > window_pixels) {
        return false;
    }
    window_pixels = 0u;

    PanelBus_Begin();
    const bool written = PanelBus_WriteByte(RAMWR) && PanelBus_SelectData() &&
                         (pixels == NULL ? PanelBus_WriteColorRepeat(color, count) :
                                           PanelBus_WritePixels(pixels, count));
    return PanelBus_End(written);
}

bool ST7789_WriteColorRepeat(uint16_t color, uint32_t count)
{
    return write_pixels(color, NULL, count);
}
