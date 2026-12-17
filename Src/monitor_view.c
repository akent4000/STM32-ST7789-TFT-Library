#include "monitor_view.h"

#include <stddef.h>
#include "st7789.h"
#include "tft_graphics.h"
#include "tft_text.h"

enum {
    BG = 0x1082, TEXT = 0xf7df, MUTED = 0xadba, RULE = 0x2946, TRACK = 0x4229,
    GOLD = 0xfd68, CYAN = 0x5e9f,
    SAMPLES = 25, STEP = 8,
    PLOT_X = 32, PLOT_Y = 84, HEIGHT = 76, MARGIN = 3
};

static const char *const labels[] = {"CPU", "RAM", "Disk", "Net RX", "Net TX", "Time"};


typedef struct {
    uint8_t values[SAMPLES];
    unsigned count;
} Trace;

static Trace traces[2];

static void append(Trace *trace, uint8_t percent)
{
    if (percent == MONITOR_NO_BAR) {
        trace->count = 0;
        return;
    }
    if (trace->count == SAMPLES) {
        for (unsigned i = 1; i < SAMPLES; ++i) trace->values[i - 1] = trace->values[i];
        --trace->count;
    }
    trace->values[trace->count++] = percent;
}

static int ordinate(uint8_t percent)
{
    return MARGIN + HEIGHT - (percent * HEIGHT + 50) / 100;
}

static bool plot(const uint16_t colors[2])
{
    /* A strip spans one sample interval. The whole graph would exceed SRAM. */
    enum { ROWS = HEIGHT + 1 + 2 * MARGIN };
    static uint16_t pixels[ROWS * STEP];
    for (unsigned strip = 0; strip < SAMPLES; ++strip) {
        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < STEP; ++x) {
                const int dy = y - MARGIN;
                const bool grid = dy >= 0 && dy <= HEIGHT &&
                    (strip < SAMPLES - 1 || x == 0) &&
                    (dy % (HEIGHT / 2) == 0 || (x == 0 && strip % 6 == 0 && dy % 4 == 0));
                pixels[y * STEP + x] = grid ? RULE : BG;
            }
        }
        for (unsigned i = 0; i < 2; ++i) {
            const Trace *t = &traces[i];
            if (strip < SAMPLES - t->count) continue;
            const unsigned index = strip - (SAMPLES - t->count);
            const int a = ordinate(t->values[index]);
            const int b = index + 1 < t->count ? ordinate(t->values[index + 1]) : a;
            int last = a;
            for (int x = 0; x < STEP && strip < SAMPLES - 1; ++x) {
                const int y = (a * (STEP - x - 1) + b * (x + 1) + STEP / 2) / STEP;
                const int lo = y < last ? y : last;
                const int hi = y > last ? y : last;
                for (int row = lo; row <= hi + 1; ++row) pixels[row * STEP + x] = colors[i];
                last = y;
            }
            if (strip == SAMPLES - 1) {
                pixels[a * STEP] = pixels[a * STEP + 1] = colors[i];
                for (int dy = -2; dy <= 2; ++dy) {
                    const int radius = dy == 2 || dy == -2 ? 1 : 2;
                    for (int dx = -radius; dx <= radius; ++dx)
                        pixels[(a + dy) * STEP + 2 + dx] = colors[i];
                }
            }
        }
        const int x = PLOT_X + strip * STEP;
        if (!ST7789_SetAddressWindow(x, PLOT_Y - MARGIN, x + STEP - 1, PLOT_Y + HEIGHT + MARGIN) ||
            !ST7789_WritePixels(pixels, ROWS * STEP)) return false;
    }
    return true;
}

static bool headline(unsigned id, int x, const MonitorRow *row, const MonitorRow *old, uint16_t color)
{
    if (!old && (!TFT_FillCircle(x + 3, 54, 3, color) ||
                 !TFT_DrawString(x + 12, 51, labels[id], TEXT, BG))) return false;
    for (int i = 6; i < MONITOR_VALUE_WIDTH; ++i) {
        if (!old || old->value[i] != row->value[i]) {
            const char ch[] = {row->value[i], 0};
            if (!TFT_DrawStringScaled(x + 36 + (i - 6) * 18, 44, ch, 3, TEXT, BG)) return false;
        }
    }
    return true;
}

static bool icon(int y, int id, uint16_t color)
{
    if (id == 5) {
        return TFT_DrawCircle(19, y, 7, color) && TFT_DrawVLine(19, y - 4, 5, color) &&
               TFT_DrawLine(19, y, 22, y + 2, color);
    }
    if (id == 3 || id == 4) {
        const int tip = id == 3 ? 6 : -6;
        return TFT_DrawVLine(19, y - 6, 13, color) &&
               TFT_DrawLine(13, y, 19, y + tip, color) &&
               TFT_DrawLine(25, y, 19, y + tip, color);
    }
    return TFT_DrawRect(12, y - 5, 15, 11, color) &&
           TFT_DrawHLine(15, y + 2, 5, color) && TFT_DrawPixel(23, y + 2, color);
}

static bool draw_row(unsigned id, int y, const MonitorRow *row, const MonitorRow *old, uint16_t accent)
{
    const uint16_t color = MUTED;
    if (!old && (!TFT_DrawHLine(12, y - 17, 216, RULE) || !icon(y, id, color) ||
                 !TFT_DrawString(36, y - 3, labels[id], MUTED, BG))) return false;

    const bool percent = id < 3;
    if (percent && (!old || old->bar != row->bar)) {
        const int filled = row->bar == MONITOR_NO_BAR ? 0 : row->bar;
        for (int i = 0; i < 20; ++i) {
            if (!TFT_FillRect(68 + 5 * i, y - 3, 4, 7, i * 5 + 2 < filled ? accent : TRACK))
                return false;
        }
    }
    for (int i = percent ? 6 : 0; i < MONITOR_VALUE_WIDTH; ++i) {
        if (!old || old->value[i] != row->value[i]) {
            const char ch[] = {row->value[i], 0};
            if (!TFT_DrawStringScaled(108 + 12 * i, y - 7, ch, 2, TEXT, BG)) return false;
        }
    }
    return true;
}

bool MonitorView_Draw(const MonitorFrame *old, const MonitorFrame *next, Connection state)
{
    const uint16_t accent = next->accent;
    const bool reset = !old || state != LIVE || old->accent != accent;
    if (reset) {
        const char *status = state == WAITING ? "Wait" : state == OFFLINE ? "Offline" : "Live";
        if (!old || state != LIVE) traces[0].count = traces[1].count = 0;
        if (!TFT_FillScreen(BG) ||
            !TFT_FillRect(12, 16, 3, 8, accent) || !TFT_FillRect(18, 9, 3, 15, accent) ||
            !TFT_FillRect(24, 12, 3, 12, accent) ||
            !TFT_DrawStringScaled(36, 10, "PC Monitor", 2, TEXT, BG) ||
            !TFT_FillCircle(178, 17, 3, state == LIVE ? accent : MUTED) ||
            !TFT_DrawString(187, 14, status, TEXT, BG) ||
            !TFT_DrawHLine(12, 33, 216, RULE)) return false;
        if (state != LIVE)
            return TFT_DrawString(12, 56, state == WAITING ? "Start PC Monitor" :
                                  "Check the PC connection", MUTED, BG);
        if (!TFT_DrawString(8, 81, "100", MUTED, BG) ||
                       !TFT_DrawString(14, 119, "50", MUTED, BG) ||
                       !TFT_DrawString(20, 157, "0", MUTED, BG)) return false;
    }
    const uint16_t colors[] = {accent, (accent & 0xf800) > 0xb800 ? CYAN : GOLD};
    for (unsigned i = 0; i < MONITOR_METRIC_COUNT; ++i) {
        const MonitorRow *prev = reset ? NULL : &old->rows[i];
        if (i < 2) {
            append(&traces[i], next->rows[i].bar);
            if (!headline(i, 12 + i * 112, &next->rows[i], prev, colors[i])) return false;
        } else if (!draw_row(i, 192 + (i - 2) * 36, &next->rows[i], prev, accent)) {
            return false;
        }
    }
    return plot(colors);
}
