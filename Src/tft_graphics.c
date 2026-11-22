#include "tft_graphics.h"

#include "st7789.h"

uint16_t TFT_RGB565(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)((uint16_t)(r & 0xf8u) << 8 |
                      (uint16_t)(g & 0xfcu) << 3 | b >> 3);
}

static bool fill_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color)
{
    const int32_t width = ST7789_GetWidth();
    const int32_t height = ST7789_GetHeight();
    int32_t right = x + w;
    int32_t bottom = y + h;
    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }
    if (right > width) {
        right = width;
    }
    if (bottom > height) {
        bottom = height;
    }
    if (right <= x || bottom <= y) {
        return true;
    }

    return ST7789_SetAddressWindow((uint16_t)x, (uint16_t)y,
                                   (uint16_t)(right - 1), (uint16_t)(bottom - 1)) &&
           ST7789_WriteColorRepeat(color, (uint32_t)(right - x) * (uint32_t)(bottom - y));
}

bool TFT_DrawPixel(int16_t x, int16_t y, uint16_t color)
{
    return fill_rect(x, y, 1, 1, color);
}

bool TFT_DrawHLine(int16_t x, int16_t y, int16_t w, uint16_t color)
{
    return fill_rect(x, y, w, 1, color);
}

bool TFT_DrawVLine(int16_t x, int16_t y, int16_t h, uint16_t color)
{
    return fill_rect(x, y, 1, h, color);
}

bool TFT_FillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    return fill_rect(x, y, w, h, color);
}

bool TFT_FillScreen(uint16_t color)
{
    const uint16_t width = ST7789_GetWidth();
    const uint16_t height = ST7789_GetHeight();
    return width != 0u && height != 0u && fill_rect(0, 0, width, height, color);
}

bool TFT_DrawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    if (w <= 0 || h <= 0) {
        return true;
    }
    if (w == 1 || h == 1) {
        return fill_rect(x, y, w, h, color);
    }

    return fill_rect(x, y, w, 1, color) && fill_rect(x, (int32_t)y + h - 1, w, 1, color) &&
           fill_rect(x, (int32_t)y + 1, 1, h - 2, color) &&
           fill_rect((int32_t)x + w - 1, (int32_t)y + 1, 1, h - 2, color);
}

static void swap(int32_t *a, int32_t *b)
{
    const int32_t original = *a;
    *a = *b;
    *b = original;
}

bool TFT_DrawLine(int16_t start_x, int16_t start_y, int16_t end_x, int16_t end_y,
                  uint16_t color)
{
    int32_t x0 = start_x;
    int32_t y0 = start_y;
    int32_t x1 = end_x;
    int32_t y1 = end_y;
    if (y0 == y1) {
        if (x1 < x0) {
            swap(&x0, &x1);
        }
        return fill_rect(x0, y0, x1 - x0 + 1, 1, color);
    }
    if (x0 == x1) {
        if (y1 < y0) {
            swap(&y0, &y1);
        }
        return fill_rect(x0, y0, 1, y1 - y0 + 1, color);
    }

    const int32_t dx = x1 - x0;
    const int32_t dy = y1 - y0;
    const bool steep = (dy < 0 ? -dy : dy) > (dx < 0 ? -dx : dx);
    if (steep) {
        swap(&x0, &y0);
        swap(&x1, &y1);
    }
    if (x1 < x0) {
        swap(&x0, &x1);
        swap(&y0, &y1);
    }

    const int32_t major_limit = steep ? ST7789_GetHeight() : ST7789_GetWidth();
    const int32_t first = x0 < 0 ? 0 : x0;
    const int32_t last = x1 < major_limit ? x1 : major_limit - 1;
    if (first > last) {
        return true;
    }

    const uint32_t major = (uint32_t)(x1 - x0);
    const int32_t direction = y1 < y0 ? -1 : 1;
    const uint32_t minor = (uint32_t)((y1 - y0) * direction);
    /* Advance Bresenham to the first visible major coordinate without losing phase.
       Both factors are at most 65535, so the biased product fits in uint32_t. */
    const uint32_t initial = (uint32_t)(first - x0) * minor + major / 2u;
    uint32_t error = initial % major;
    int32_t y = y0 + direction * (int32_t)(initial / major);
    for (int32_t x = first; x <= last; ++x) {
        const bool written = steep ? fill_rect(y, x, 1, 1, color) : fill_rect(x, y, 1, 1, color);
        if (!written) {
            return false;
        }
        error += minor;
        if (error >= major) {
            error -= major;
            y += direction;
        }
    }
    return true;
}

static bool circle_points(int32_t cx, int32_t cy, int32_t x, int32_t y, uint16_t color)
{
    return fill_rect(cx + x, cy + y, 1, 1, color) &&
           fill_rect(cx - x, cy + y, 1, 1, color) &&
           fill_rect(cx + x, cy - y, 1, 1, color) &&
           fill_rect(cx - x, cy - y, 1, 1, color);
}

static bool circle_spans(int32_t cx, int32_t cy, int32_t extent, int32_t dy, uint16_t color)
{
    return fill_rect(cx - extent, cy + dy, 2 * extent + 1, 1, color) &&
           (dy == 0 || fill_rect(cx - extent, cy - dy, 2 * extent + 1, 1, color));
}

static bool draw_circle(int32_t cx, int32_t cy, int32_t radius, uint16_t color, bool filled)
{
    if (radius < 0 || cx + radius < 0 || cy + radius < 0 ||
        cx - radius >= ST7789_GetWidth() || cy - radius >= ST7789_GetHeight()) {
        return true;
    }
    if (radius == 0) {
        return fill_rect(cx, cy, 1, 1, color);
    }

    int32_t x = radius;
    int32_t error = 1 - radius;
    for (int32_t y = 0; y <= x; ++y) {
        if (filled) {
            if (!circle_spans(cx, cy, x, y, color)) {
                return false;
            }
        } else if (!circle_points(cx, cy, x, y, color) ||
                   (x != y && !circle_points(cx, cy, y, x, color))) {
            return false;
        }

        if (error < 0) {
            error += 2 * y + 3;
        } else {
            /* Emit the final span at the reflected row before x changes. */
            if (filled && x != y && !circle_spans(cx, cy, y, x, color)) {
                return false;
            }
            --x;
            error += 2 * (y - x) + 3;
        }
    }
    return true;
}

bool TFT_DrawCircle(int16_t cx, int16_t cy, int16_t radius, uint16_t color)
{
    return draw_circle(cx, cy, radius, color, false);
}

bool TFT_FillCircle(int16_t cx, int16_t cy, int16_t radius, uint16_t color)
{
    return draw_circle(cx, cy, radius, color, true);
}
