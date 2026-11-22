#include "pc_monitor.h"

#include "clock.h"
#include "pc_monitor_protocol.h"
#include "pc_monitor_rtt.h"
#include "st7789.h"
#include "tft_fonts.h"
#include "tft_graphics.h"
#include "tft_text.h"
#include "timebase.h"
#include "usart1.h"

#include <stddef.h>

enum {
    BACKGROUND = 0x1082,
    TEXT = 0xef7d,
    MUTED = 0xa575,
    RULE = 0x31a7,
    TRACK = 0x4249,
    DEFAULT_ACCENT = 0x66f8,
    CONTENT_X = 16,
    CONTENT_WIDTH = 208,
    ROW_Y = 48,
    ROW_HEIGHT = 44,
    ROW_RULE_OFFSET = 40,
    BAR_OFFSET = 28,
    BAR_HEIGHT = 4,
    GLYPH_WIDTH_2X = (TFT_FONT_WIDTH + 1) * 2,
    GLYPH_HEIGHT_2X = (TFT_FONT_HEIGHT + 1) * 2,
    OFFLINE_MS = 8000
};

typedef enum { WAITING, LIVE, OFFLINE } Connection;

static const char *const labels[MONITOR_METRIC_COUNT] = {
    "CPU", "RAM", "Disk", "Net RX", "Net TX", "Time"
};

static bool draw_large_char(int16_t x, int16_t y, char ch, uint16_t fg, uint16_t bg)
{
    uint16_t pixels[GLYPH_WIDTH_2X * GLYPH_HEIGHT_2X];
    const uint8_t *const glyph = TFT_Font5x7(ch);
    unsigned index = 0;
    for (unsigned row = 0; row < GLYPH_HEIGHT_2X; ++row) {
        const uint8_t bits = row / 2u < TFT_FONT_HEIGHT ? glyph[row / 2u] : 0u;
        for (unsigned col = 0; col < GLYPH_WIDTH_2X; ++col) {
            const bool ink = col / 2u < TFT_FONT_WIDTH && (bits & (0x10u >> (col / 2u))) != 0u;
            pixels[index++] = ink ? fg : bg;
        }
    }
    return ST7789_SetAddressWindow((uint16_t)x, (uint16_t)y, (uint16_t)(x + GLYPH_WIDTH_2X - 1),
                                   (uint16_t)(y + GLYPH_HEIGHT_2X - 1)) &&
           ST7789_WritePixels(pixels, index);
}

static bool draw_track(int16_t y)
{
    if (!TFT_FillRect(CONTENT_X, y, CONTENT_WIDTH, BAR_HEIGHT, TRACK)) {
        return false;
    }
    for (int16_t tick = CONTENT_WIDTH / 4; tick < CONTENT_WIDTH; tick += CONTENT_WIDTH / 4) {
        if (!TFT_DrawVLine(CONTENT_X + tick, y + BAR_HEIGHT, BAR_HEIGHT, TRACK)) {
            return false;
        }
    }
    return true;
}

static bool draw_row(unsigned slot, const MonitorRow *old, const MonitorRow *row, uint16_t accent, bool recolor)
{
    const int16_t y = ROW_Y + slot * ROW_HEIGHT;
    const bool has_bar = row->bar != MONITOR_NO_BAR;
    const int16_t value_y = y + (has_bar ? 8 : 12);
    const bool redraw = old == NULL || old->metric != row->metric ||
                        (old->bar != MONITOR_NO_BAR) != has_bar;
    if (redraw && (!TFT_FillRect(CONTENT_X, y, CONTENT_WIDTH, ROW_HEIGHT, BACKGROUND) ||
                   !TFT_DrawHLine(CONTENT_X, y + ROW_RULE_OFFSET, CONTENT_WIDTH, RULE) ||
                   !TFT_DrawString(CONTENT_X, value_y + 4, labels[row->metric], MUTED, BACKGROUND))) {
        return false;
    }

    for (unsigned col = 0; col < MONITOR_VALUE_WIDTH; ++col) {
        const char before = redraw ? ' ' : old->value[col];
        const int16_t x = CONTENT_X + CONTENT_WIDTH - (MONITOR_VALUE_WIDTH - col) * GLYPH_WIDTH_2X;
        if (before != row->value[col] && !draw_large_char(x, value_y, row->value[col], TEXT, BACKGROUND)) {
            return false;
        }
    }

    if (has_bar) {
        const int16_t bar_y = y + BAR_OFFSET;
        const int16_t filled = CONTENT_WIDTH * row->bar / 100;
        const int16_t before = redraw ? 0 : CONTENT_WIDTH * old->bar / 100;
        const int16_t painted = recolor ? 0 : before;
        if (redraw && !draw_track(bar_y)) {
            return false;
        }
        if (filled > painted && !TFT_FillRect(CONTENT_X + painted, bar_y, filled - painted, BAR_HEIGHT, accent)) {
            return false;
        }
        if (filled < before) {
            return TFT_FillRect(CONTENT_X + filled, bar_y, before - filled, BAR_HEIGHT, TRACK);
        }
    }
    return true;
}

static bool draw_status(Connection state, uint16_t accent)
{
    static const char *const labels[] = { "Waiting", "Live   ", "Offline" };
    return TFT_FillRect(172, 20, 4, 4, state == LIVE ? accent : TRACK) &&
           TFT_DrawString(182, 19, labels[state], state == LIVE ? TEXT : MUTED, BACKGROUND);
}

static bool draw_empty(Connection state)
{
    /* Equal widths erase the previous message when the connection state changes. */
    static const char *const messages[] = {
        "Start PC Monitor       ", "No metrics selected    ", "Check the PC connection"
    };
    return TFT_DrawString(CONTENT_X, ROW_Y + 16, messages[state], MUTED, BACKGROUND);
}

static bool draw_update(const MonitorFrame *old, const MonitorFrame *next, Connection before, Connection state)
{
    const bool recolor = old->accent != next->accent;
    if ((state != before || recolor) && !draw_status(state, next->accent)) {
        return false;
    }
    for (unsigned slot = next->count; slot < old->count; ++slot) {
        if (!TFT_FillRect(CONTENT_X, ROW_Y + slot * ROW_HEIGHT, CONTENT_WIDTH, ROW_HEIGHT, BACKGROUND)) {
            return false;
        }
    }
    for (unsigned slot = 0; slot < next->count; ++slot) {
        const MonitorRow *previous = slot < old->count ? &old->rows[slot] : NULL;
        if (!draw_row(slot, previous, &next->rows[slot], next->accent, recolor)) {
            return false;
        }
    }
    if (next->count == 0u && (old->count != 0u || before != state)) {
        return draw_empty(state);
    }
    return true;
}

static bool draw_start_screen(void)
{
    if (!TFT_FillScreen(BACKGROUND) || !draw_status(WAITING, DEFAULT_ACCENT) ||
        !TFT_DrawHLine(CONTENT_X, 40, CONTENT_WIDTH, RULE) || !draw_empty(WAITING)) {
        return false;
    }
    const char *title = "PC Monitor";
    for (int16_t x = CONTENT_X; *title != '\0'; ++title, x += GLYPH_WIDTH_2X) {
        if (!draw_large_char(x, 14, *title, TEXT, BACKGROUND)) {
            return false;
        }
    }
    return true;
}

void PcMonitor_Run(void)
{
    static MonitorParser uart_parser, rtt_parser;
    static MonitorFrame frames[2];
    MonitorFrame *current = &frames[0];
    MonitorFrame *pending = &frames[1];
    Connection state = WAITING;
    uint32_t updated = 0;

    if (ST7789_GetWidth() < 240u || ST7789_GetHeight() < 320u || !draw_start_screen()) {
        return;
    }
    current->accent = DEFAULT_ACCENT;
    USART1_Init(Clock_Pclk2Hz());

    for (;;) {
        uint8_t byte;
        const bool from_uart = USART1_Read(&byte) && MonitorParser_Push(&uart_parser, byte, pending);
        if (from_uart || (MonitorRtt_Read(&byte) && MonitorParser_Push(&rtt_parser, byte, pending))) {
            if (!draw_update(current, pending, state, LIVE)) {
                return;
            }
            MonitorFrame *old = current;
            current = pending;
            pending = old;
            state = LIVE;
            updated = Timebase_NowMs();
            if (from_uart) {
                USART1_Write(MONITOR_ACK);
            } else {
                MonitorRtt_Write(MONITOR_ACK);
            }
        } else if (state == LIVE && Timebase_NowMs() - updated >= OFFLINE_MS) {
            pending->count = 0;
            pending->accent = current->accent;
            if (!draw_update(current, pending, state, OFFLINE)) {
                return;
            }
            current->count = 0;
            state = OFFLINE;
        }
    }
}
