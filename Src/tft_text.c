#include "tft_text.h"

#include <stddef.h>

#include "st7789.h"
#include "tft_fonts.h"

enum {
    CELL_WIDTH = TFT_FONT_WIDTH + 1,
    CELL_HEIGHT = TFT_FONT_HEIGHT + 1
};

static bool draw_char(int32_t x, int32_t y, char ch, uint8_t scale, uint16_t fg, uint16_t bg)
{
    const int32_t width = ST7789_GetWidth();
    const int32_t height = ST7789_GetHeight();
    const int32_t left = x < 0 ? 0 : x;
    const int32_t top = y < 0 ? 0 : y;
    const int32_t right = x + CELL_WIDTH * scale < width ? x + CELL_WIDTH * scale : width;
    const int32_t bottom = y + CELL_HEIGHT * scale < height ? y + CELL_HEIGHT * scale : height;
    if (left >= right || top >= bottom) {
        return true;
    }

    uint16_t pixels[CELL_WIDTH * CELL_HEIGHT];
    const uint8_t *const glyph = TFT_Font5x7(ch);
    /* Send as many complete rows as fit in the original 96-byte buffer. */
    const int32_t rows = (CELL_WIDTH * CELL_HEIGHT) / (right - left);
    for (int32_t start = top; start < bottom; start += rows) {
        const int32_t end = start + rows < bottom ? start + rows : bottom;
        uint32_t count = 0;
        for (int32_t py = start; py < end; ++py) {
            const int32_t row = (py - y) / scale;
            const uint8_t bits = row < TFT_FONT_HEIGHT ? glyph[row] : 0u;
            for (int32_t px = left; px < right; ++px) {
                const int32_t col = (px - x) / scale;
                pixels[count++] = (bits & (0x10u >> col)) ? fg : bg;
            }
        }
        if (!ST7789_SetAddressWindow(left, start, right - 1, end - 1) ||
            !ST7789_WritePixels(pixels, count)) {
            return false;
        }
    }
    return true;
}

bool TFT_DrawString(int16_t x, int16_t y, const char *text, uint16_t fg, uint16_t bg)
{
    return TFT_DrawStringScaled(x, y, text, 1, fg, bg);
}

bool TFT_DrawStringScaled(int16_t x, int16_t y, const char *text, uint8_t scale,
                          uint16_t fg, uint16_t bg)
{
    if (scale == 0 || scale > 8) {
        return false;
    }
    if (text == NULL) {
        return true;
    }
    const int32_t width = ST7789_GetWidth();
    const int32_t height = ST7789_GetHeight();
    const int32_t margin = x > width - CELL_WIDTH * scale ? 0 : x;
    int32_t column = x;
    int32_t row = y;
    for (; *text != '\0' && row < height; ++text) {
        if (*text == '\n') {
            column = margin;
            row += CELL_HEIGHT * scale;
            continue;
        }
        if (column > width - CELL_WIDTH * scale && column != margin) {
            column = margin;
            row += CELL_HEIGHT * scale;
        }
        if (row < height && !draw_char(column, row, *text, scale, fg, bg)) {
            return false;
        }
        column += CELL_WIDTH * scale;
    }
    return true;
}

bool TFT_DrawInt(int16_t x, int16_t y, int32_t value, uint16_t fg, uint16_t bg)
{
    char buffer[12];
    char *first = buffer + sizeof buffer - 1;
    *first = '\0';
    uint32_t magnitude = (uint32_t)value;
    if (value < 0) {
        magnitude = 0u - magnitude;
    }
    do {
        *--first = (char)('0' + magnitude % 10u);
        magnitude /= 10u;
    } while (magnitude != 0u);
    if (value < 0) {
        *--first = '-';
    }
    return TFT_DrawString(x, y, first, fg, bg);
}
