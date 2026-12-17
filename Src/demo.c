#include "demo.h"

#include "st7789.h"
#include "tft_graphics.h"
#include "tft_text.h"
#include "timebase.h"

static bool draw_shapes(int16_t width, int16_t height)
{
    const int16_t left = width / 4;
    const int16_t right = width - left;
    const int16_t y = height / 3;

    return TFT_DrawString(left - 12, 46, "DRAW", TFT_WHITE, TFT_BLACK) &&
           TFT_DrawString(right - 12, 46, "FILL", TFT_WHITE, TFT_BLACK) &&
           TFT_DrawRect(left - 24, y - 14, 48, 28, TFT_CYAN) &&
           TFT_FillRect(right - 24, y - 14, 48, 28, TFT_CYAN) &&
           TFT_DrawCircle(left, y + 44, 17, TFT_YELLOW) &&
           TFT_FillCircle(right, y + 44, 17, TFT_YELLOW);
}

static bool draw_wave(int16_t width, int16_t height)
{
    const int16_t left = 20;
    const int16_t bottom = height - 20;
    const int16_t peak = height * 2 / 3 + 16;
    const int16_t step = (width - 2 * left) / 4;

    if (!TFT_DrawString(left, peak - 20, "TRIANGLE WAVE", TFT_GREEN, TFT_BLACK) ||
        !TFT_DrawVLine(left, peak - 5, bottom - peak + 6, TFT_WHITE) ||
        !TFT_DrawHLine(left, bottom, 4 * step + 6, TFT_WHITE)) {
        return false;
    }

    /* The yellow tip advances one column at a time. */
    int16_t previous = bottom;
    for (int16_t i = 1; i <= 4 * step; ++i) {
        const int16_t phase = i % (2 * step);
        const int16_t level = phase <= step ? phase : 2 * step - phase;
        const int16_t x = left + i;
        const int16_t y = bottom - level * (bottom - peak) / step;
        if (!TFT_DrawLine(x - 1, previous, x, y, TFT_GREEN) ||
            !TFT_FillRect(x + 1, y - 2, 5, 5, TFT_YELLOW)) {
            return false;
        }
        Timebase_DelayMs(16u);
        if (!TFT_FillRect(x + 1, y - 2, 5, 5, TFT_BLACK) ||
            (y >= bottom - 2 && !TFT_DrawHLine(x + 1, bottom, 5, TFT_WHITE))) {
            return false;
        }
        previous = y;
    }
    Timebase_DelayMs(500u);
    return true;
}

bool Demo_ShowColors(void)
{
    /* main.c has already filled the screen with red. */
    const uint16_t colors[] = {TFT_GREEN, TFT_BLUE};
    for (unsigned i = 0; i < sizeof colors / sizeof colors[0]; ++i) {
        Timebase_DelayMs(500u);
        if (!TFT_FillScreen(colors[i])) {
            return false;
        }
    }

    Timebase_DelayMs(500u);
    return true;
}

static bool draw_graphics(int16_t w, int16_t h)
{
    return TFT_DrawRect(0, 0, w, h, TFT_WHITE) &&
           TFT_DrawPixel(0, 0, TFT_RED) &&
           TFT_DrawPixel(w - 1, 0, TFT_GREEN) &&
           TFT_DrawPixel(0, h - 1, TFT_BLUE) &&
           TFT_DrawPixel(w - 1, h - 1, TFT_YELLOW) &&
           TFT_DrawString(16, 15, "STM32 + ST7789", TFT_WHITE, TFT_BLACK) &&
           TFT_DrawInt(w - 70, 15, w, TFT_CYAN, TFT_BLACK) &&
           TFT_DrawString(w - 46, 15, "x", TFT_WHITE, TFT_BLACK) &&
           TFT_DrawInt(w - 34, 15, h, TFT_CYAN, TFT_BLACK) &&
           TFT_DrawHLine(16, 34, w - 32, TFT_WHITE) &&
           draw_shapes(w, h) &&
           draw_wave(w, h);
}

enum { RADIUS = 9, DIAMETER = 2 * RADIUS + 1, STEP_X = 3, STEP_Y = 2 };

static int16_t advance(int16_t position, int16_t *speed, int16_t low, int16_t high)
{
    const int16_t next = position + *speed;
    if (next <= low || next >= high) {
        *speed = -*speed;
        return next <= low ? low : high;
    }
    return next;
}

static bool draw_ball(int16_t old_x, int16_t old_y, int16_t x, int16_t y)
{
    /* Compose the union of both positions before touching display memory. */
    static uint16_t pixels[(DIAMETER + STEP_X) * (DIAMETER + STEP_Y)];
    const int16_t left = (x < old_x ? x : old_x) - RADIUS;
    const int16_t right = (x > old_x ? x : old_x) + RADIUS;
    const int16_t top = (y < old_y ? y : old_y) - RADIUS;
    const int16_t bottom = (y > old_y ? y : old_y) + RADIUS;
    unsigned count = 0;
    for (int row = top; row <= bottom; ++row) {
        const int dy = row - y;
        for (int col = left; col <= right; ++col) {
            const int dx = col - x;
            pixels[count++] = dx * dx + dy * dy <= RADIUS * RADIUS ? TFT_CYAN : TFT_BLACK;
        }
    }
    return ST7789_SetAddressWindow(left, top, right, bottom) &&
           ST7789_WritePixels(pixels, count);
}

static bool draw_text(int16_t w, int16_t h)
{
    const int16_t top = h / 2 + 32;
    if (!TFT_DrawString(w / 2 - 48, 12, "1x  ASCII  5 x 7", TFT_WHITE, TFT_BLACK) ||
        !TFT_DrawStringScaled(w / 2 - 60, 34, "2x  RGB565", 2, TFT_CYAN, TFT_BLACK) ||
        !TFT_DrawStringScaled(w / 2 - 81, 64, "3x  STM32", 3, TFT_YELLOW, TFT_BLACK) ||
        !TFT_DrawStringScaled(w / 2 - 108, 104, "4x ST7789", 4, TFT_GREEN, TFT_BLACK) ||
        !TFT_DrawRect(12, top, w - 24, h - top - 12, TFT_WHITE)) {
        return false;
    }

    int16_t x = 26, y = top + 14;
    int16_t dx = STEP_X, dy = STEP_Y;
    for (unsigned frame = 0; frame < 250; ++frame) {
        const int16_t old_x = x, old_y = y;
        x = advance(x, &dx, 13 + RADIUS, w - 14 - RADIUS);
        y = advance(y, &dy, top + 1 + RADIUS, h - 14 - RADIUS);
        if (!draw_ball(old_x, old_y, x, y)) {
            return false;
        }
        Timebase_DelayMs(16u);
    }
    return true;
}

bool Demo_ShowPage(bool text_page)
{
    const int16_t w = (int16_t)ST7789_GetWidth();
    const int16_t h = (int16_t)ST7789_GetHeight();
    return TFT_FillScreen(TFT_BLACK) &&
           (text_page ? draw_text(w, h) : draw_graphics(w, h));
}
