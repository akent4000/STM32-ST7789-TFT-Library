#include "demo.h"

#include "st7789.h"
#include "tft_graphics.h"
#include "tft_text.h"
#include "timebase.h"

static int16_t sample_height(unsigned sample)
{
    const int phase = (int)(sample % 40u);
    return (int16_t)(phase <= 20 ? 3 * phase : 3 * (40 - phase));
}

static bool draw_graph(int16_t width, int16_t height)
{
    const int16_t left = 20;
    const int16_t top = height - 92;
    const int16_t baseline = height - 20;
    const int16_t right = width - 18;
    if (!TFT_DrawString(left, top - 13, "Triangle wave", TFT_WHITE, TFT_BLACK) ||
        !TFT_DrawLine(left, top, left, baseline, TFT_WHITE) ||
        !TFT_DrawLine(left, baseline, right, baseline, TFT_WHITE)) {
        return false;
    }

    int16_t old_x = left;
    int16_t old_y = baseline;
    for (unsigned i = 1u; i <= 80u; ++i) {
        const int16_t x = left + (int16_t)((right - left) * (int)i / 80);
        const int16_t y = baseline - sample_height(i);
        if (!TFT_DrawLine(old_x, old_y, x, y, TFT_GREEN)) {
            return false;
        }
        old_x = x;
        old_y = y;
    }
    return true;
}

bool Demo_Run(void)
{
    /* The main program has already painted the initial red field. */
    Timebase_DelayMs(1200u);
    if (!TFT_FillScreen(TFT_GREEN)) {
        return false;
    }
    Timebase_DelayMs(1200u);
    if (!TFT_FillScreen(TFT_BLUE)) {
        return false;
    }
    Timebase_DelayMs(1200u);

    const int16_t width = (int16_t)ST7789_GetWidth();
    const int16_t height = (int16_t)ST7789_GetHeight();
    return TFT_FillScreen(TFT_BLACK) &&
           TFT_DrawRect(0, 0, width, height, TFT_WHITE) &&
           TFT_DrawString(10, 10, "STM32 + ST7789", TFT_WHITE, TFT_BLACK) &&
           TFT_DrawInt(10, 23, -12345, TFT_CYAN, TFT_BLACK) &&
           TFT_DrawPixel(0, 0, TFT_RED) &&
           TFT_DrawPixel(width - 1, 0, TFT_GREEN) &&
           TFT_DrawPixel(0, height - 1, TFT_BLUE) &&
           TFT_DrawPixel(width - 1, height - 1, TFT_YELLOW) &&
           TFT_DrawLine(12, 39, width - 12, 65, TFT_CYAN) &&
           TFT_DrawRect(14, 76, 44, 34, TFT_YELLOW) &&
           TFT_FillRect(69, 76, 43, 34, TFT_MAGENTA) &&
           TFT_DrawCircle(147, 93, 18, TFT_RED) &&
           TFT_FillCircle(195, 93, 17, TFT_BLUE) &&
           draw_graph(width, height);
}
