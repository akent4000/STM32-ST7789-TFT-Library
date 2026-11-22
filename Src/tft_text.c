#include "tft_text.h"

#include <stddef.h>

#include "st7789.h"
#include "tft_fonts.h"

enum {
    CELL_WIDTH = TFT_FONT_WIDTH + 1,
    CELL_HEIGHT = TFT_FONT_HEIGHT + 1
};

static bool draw_char(int32_t x, int32_t y, char ch, uint16_t fg, uint16_t bg)
{
    const int32_t width = ST7789_GetWidth();
    const int32_t height = ST7789_GetHeight();
    const int32_t left = x < 0 ? 0 : x;
    const int32_t top = y < 0 ? 0 : y;
    const int32_t right = x + CELL_WIDTH < width ? x + CELL_WIDTH : width;
    const int32_t bottom = y + CELL_HEIGHT < height ? y + CELL_HEIGHT : height;
    if (left >= right || top >= bottom) {
        return true;
    }

    uint16_t pixels[CELL_WIDTH * CELL_HEIGHT];
    uint32_t count = 0;
    const uint8_t *const glyph = TFT_Font5x7(ch);
    for (int32_t row = top - y; row < bottom - y; ++row) {
        const uint8_t bits = row < TFT_FONT_HEIGHT ? glyph[row] : 0u;
        for (int32_t col = left - x; col < right - x; ++col) {
            const bool ink = col < TFT_FONT_WIDTH && (bits & (1u << (TFT_FONT_WIDTH - 1 - col)));
            pixels[count++] = ink ? fg : bg;
        }
    }
    return ST7789_SetAddressWindow((uint16_t)left, (uint16_t)top,
                                   (uint16_t)(right - 1), (uint16_t)(bottom - 1)) &&
           ST7789_WritePixels(pixels, count);
}

bool TFT_DrawChar(int16_t x, int16_t y, char ch, uint16_t fg, uint16_t bg)
{
    return draw_char(x, y, ch, fg, bg);
}

bool TFT_DrawString(int16_t x, int16_t y, const char *text, uint16_t fg, uint16_t bg)
{
    if (text == NULL) {
        return true;
    }
    const int32_t width = ST7789_GetWidth();
    const int32_t height = ST7789_GetHeight();
    const int32_t margin = x > width - CELL_WIDTH ? 0 : x;
    int32_t column = x;
    int32_t row = y;
    for (; *text != '\0' && row < height; ++text) {
        if (*text == '\n') {
            column = margin;
            row += CELL_HEIGHT;
            continue;
        }
        if (column > width - CELL_WIDTH && column != margin) {
            column = margin;
            row += CELL_HEIGHT;
        }
        if (row < height && !draw_char(column, row, *text, fg, bg)) {
            return false;
        }
        column += CELL_WIDTH;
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
