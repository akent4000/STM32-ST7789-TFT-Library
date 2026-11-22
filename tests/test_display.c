#include "panel_bus.h"
#include "st7789.h"
#include "st7789_config.h"
#include "tft_graphics.h"
#include "tft_fonts.h"
#include "tft_text.h"
#include "timebase.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static uint16_t surface[320][320];
static uint16_t x0, x1, y0, y1;
static uint16_t width = 240u;
static uint16_t height = 320u;
static bool selected, data_phase, command_sent;
static uint8_t opcode, fail_opcode;
static uint32_t waits[8];
static bool reset_levels[4];
static size_t delay_count, reset_count;
static size_t writes, command_count;
static uint8_t commands[16];

void Timebase_DelayMs(uint32_t duration_ms)
{
    CHECK(delay_count < sizeof waits / sizeof waits[0]);
    waits[delay_count++] = duration_ms;
}

void PanelBus_Reset(bool high)
{
    CHECK(reset_count < sizeof reset_levels / sizeof reset_levels[0]);
    reset_levels[reset_count++] = high;
}

void PanelBus_Begin(void)
{
    CHECK(!selected);
    selected = true;
    data_phase = false;
    command_sent = false;
}

bool PanelBus_WriteByte(uint8_t command)
{
    CHECK(selected && !data_phase && !command_sent);
    command_sent = true;
    opcode = command;
    if (command_count < sizeof commands) {
        commands[command_count++] = command;
    }
    return command != fail_opcode;
}

bool PanelBus_SelectData(void)
{
    CHECK(selected && command_sent && !data_phase);
    data_phase = true;
    return true;
}

bool PanelBus_Write(const uint8_t *bytes, size_t count)
{
    CHECK(selected && data_phase);
    if (opcode == 0x36u) {
        CHECK(count == 1u);
        width = (bytes[0] & 0x20u) != 0u ? 320u : 240u;
        height = (bytes[0] & 0x20u) != 0u ? 240u : 320u;
    } else if (opcode == 0x3au) {
        CHECK(count == 1u && bytes[0] == 0x55u);
    } else {
        CHECK(count == 4u && (opcode == 0x2au || opcode == 0x2bu));
        const uint16_t first = (uint16_t)((uint16_t)bytes[0] << 8 | bytes[1]);
        const uint16_t last = (uint16_t)((uint16_t)bytes[2] << 8 | bytes[3]);
        CHECK(first <= last);
        if (opcode == 0x2au) {
            CHECK(last < width);
            x0 = first;
            x1 = last;
        } else {
            CHECK(last < height);
            y0 = first;
            y1 = last;
        }
    }
    return true;
}

static bool write_pixels(uint16_t color, const uint16_t *pixels, uint32_t count)
{
    CHECK(selected && data_phase && opcode == 0x2cu);
    const uint32_t cols = x1 - x0 + 1u;
    CHECK(count <= cols * (y1 - y0 + 1u));
    for (uint32_t i = 0; i < count; ++i) {
        surface[y0 + i / cols][x0 + i % cols] = pixels == NULL ? color : pixels[i];
    }
    ++writes;
    return true;
}

bool PanelBus_WriteColorRepeat(uint16_t color, uint32_t count)
{
    return write_pixels(color, NULL, count);
}

bool PanelBus_WritePixels(const uint16_t *pixels, uint32_t count)
{
    CHECK(pixels != NULL);
    return write_pixels(0u, pixels, count);
}

bool PanelBus_End(bool written)
{
    CHECK(selected && command_sent);
    selected = false;
    return written;
}

static void clear_surface(void)
{
    memset(surface, 0, sizeof surface);
    writes = 0;
}

static size_t lit_pixels(void)
{
    size_t area = 0;
    for (size_t y = 0; y < 320u; ++y) {
        for (size_t x = 0; x < 320u; ++x) {
            area += surface[y][x] != 0u;
        }
    }
    return area;
}

static void test_driver(void)
{
    CHECK(!ST7789_SetRotation(0));
    CHECK(!ST7789_SetAddressWindow(0, 0, 0, 0));
    CHECK(!ST7789_WriteColorRepeat(TFT_RED, 1));
    CHECK(ST7789_Init());
    const uint8_t init[] = {0x11u, 0x3au, 0x36u, 0x21u, 0x29u};
    CHECK(command_count == sizeof init && memcmp(commands, init, sizeof init) == 0);
    CHECK(reset_count == 3u && reset_levels[0] && !reset_levels[1] && reset_levels[2]);
    CHECK(delay_count == 5u);
    CHECK(waits[0] >= 10u && waits[1] >= 20u && waits[2] >= 120u && waits[3] >= 120u);

    CHECK(TFT_RGB565(255, 0, 0) == TFT_RED);
    CHECK(TFT_RGB565(0, 255, 0) == TFT_GREEN);
    CHECK(TFT_RGB565(0, 0, 255) == TFT_BLUE);
    CHECK(TFT_RGB565(255, 255, 255) == TFT_WHITE);
    CHECK(TFT_RGB565(0, 0, 0) == TFT_BLACK);
    CHECK(TFT_RGB565(0x42, 0x83, 0xc1) == 0x4418u);

    CHECK(TFT_FillScreen(TFT_RED));
    CHECK(surface[0][0] == TFT_RED && surface[319][239] == TFT_RED);
    CHECK(writes == 1u && lit_pixels() == 76800u);
    for (uint8_t rotation = 0; rotation < 4u; ++rotation) {
        CHECK(ST7789_SetRotation(rotation));
        CHECK(ST7789_GetWidth() == (rotation & 1u ? 320u : 240u));
        CHECK(ST7789_GetHeight() == (rotation & 1u ? 240u : 320u));
    }
    CHECK(!ST7789_SetRotation(4u));
    CHECK(!ST7789_SetRotation(255u));
    CHECK(ST7789_GetWidth() == 320u && ST7789_GetHeight() == 240u);
    CHECK(ST7789_SetRotation(0u));
    CHECK(!ST7789_SetAddressWindow(1, 0, 0, 0));
    CHECK(!ST7789_SetAddressWindow(0, 0, 240, 319));
    CHECK(!ST7789_SetAddressWindow(0, 0, 239, 320));
    CHECK(ST7789_SetAddressWindow(239, 319, 239, 319));
    CHECK(!ST7789_WriteColorRepeat(TFT_RED, 2));
    CHECK(ST7789_WriteColorRepeat(TFT_GREEN, 1));
    CHECK(!ST7789_WriteColorRepeat(TFT_RED, 1));

    CHECK(ST7789_SetAddressWindow(0, 0, 1, 1));
    fail_opcode = 0x2bu;
    CHECK(!ST7789_SetAddressWindow(4, 4, 5, 5));
    CHECK(!ST7789_WriteColorRepeat(TFT_RED, 1));
    fail_opcode = 0x2cu;
    CHECK(!TFT_DrawPixel(5, 5, TFT_RED));
    CHECK(!ST7789_WriteColorRepeat(TFT_RED, 1));
    CHECK(!selected);
    fail_opcode = 0u;
}

static void test_rectangles(void)
{
    clear_surface();
    CHECK(TFT_DrawPixel(-1, 0, TFT_GREEN));
    CHECK(TFT_DrawPixel(0, -1, TFT_GREEN));
    CHECK(TFT_DrawPixel(240, 0, TFT_GREEN));
    CHECK(TFT_DrawPixel(0, 320, TFT_GREEN));
    CHECK(TFT_FillRect(10, 10, 0, 4, TFT_GREEN));
    CHECK(TFT_FillRect(10, 10, 4, -4, TFT_GREEN));
    CHECK(TFT_DrawRect(10, 10, -4, 4, TFT_GREEN));
    CHECK(writes == 0u);
    CHECK(TFT_FillRect(-2, -3, 5, 5, TFT_GREEN));
    CHECK(writes == 1u && lit_pixels() == 6u && surface[1][2] == TFT_GREEN);

    clear_surface();
    CHECK(TFT_DrawRect(-2, 1, 5, 4, TFT_RED));
    CHECK(lit_pixels() == 8u && surface[2][2] == TFT_RED && surface[2][0] == TFT_BLACK);

    clear_surface();
    CHECK(TFT_DrawHLine(-10, 319, 250, TFT_BLUE));
    CHECK(TFT_DrawVLine(239, 0, 320, TFT_BLUE));
    CHECK(writes == 2u && lit_pixels() == 559u && surface[319][239] == TFT_BLUE);
}

static void test_lines(void)
{
    static const int16_t ends[][2] = {
        {5, 2}, {2, 5}, {-2, 5}, {-5, 2}, {-5, -2}, {-2, -5}, {2, -5}, {5, -2}
    };
    static const int16_t minor[] = {0, 0, 1, 1, 2, 2};
    for (size_t octant = 0; octant < sizeof ends / sizeof ends[0]; ++octant) {
        const int16_t dx = ends[octant][0];
        const int16_t dy = ends[octant][1];
        const bool steep = abs(dy) > abs(dx);
        clear_surface();
        CHECK(TFT_DrawLine(10, 10, 10 + dx, 10 + dy, TFT_CYAN));
        CHECK(lit_pixels() == 6u);
        CHECK(TFT_DrawLine(10 + dx, 10 + dy, 10, 10, TFT_GREEN));
        CHECK(lit_pixels() == 6u);
        for (int16_t i = 0; i <= 5; ++i) {
            const int16_t x = 10 + (dx < 0 ? -1 : 1) * (steep ? minor[i] : i);
            const int16_t y = 10 + (dy < 0 ? -1 : 1) * (steep ? i : minor[i]);
            CHECK(surface[y][x] == TFT_GREEN);
        }
    }

    clear_surface();
    CHECK(TFT_DrawLine(INT16_MIN, INT16_MIN, INT16_MAX, INT16_MAX, TFT_YELLOW));
    CHECK(lit_pixels() == 240u && surface[239][239] == TFT_YELLOW);
    CHECK(TFT_DrawLine(INT16_MAX, 319, INT16_MIN, 319, TFT_BLUE));
    CHECK(surface[319][0] == TFT_BLUE && surface[319][239] == TFT_BLUE);
    CHECK(TFT_DrawLine(239, 320, 239, 318, TFT_WHITE));
    CHECK(surface[318][239] == TFT_WHITE && surface[319][239] == TFT_WHITE);

    clear_surface();
    CHECK(TFT_DrawLine(-10, -3, 20, 7, TFT_WHITE));
    CHECK(lit_pixels() == 21u && surface[0][0] == TFT_WHITE && surface[7][20] == TFT_WHITE);
    CHECK(TFT_DrawLine(239, 319, 239, 319, TFT_RED));
    CHECK(surface[319][239] == TFT_RED);
    CHECK(TFT_DrawLine(-30, 120, -10, 200, TFT_GREEN));
    CHECK(lit_pixels() == 22u);
}

static void test_circles(void)
{
    clear_surface();
    CHECK(TFT_DrawCircle(0, 0, 2, TFT_BLUE));
    CHECK(lit_pixels() == 4u && surface[1][2] == TFT_BLUE && surface[1][1] == TFT_BLACK);
    CHECK(TFT_FillCircle(0, 0, 2, TFT_WHITE));
    CHECK(lit_pixels() == 8u && surface[1][1] == TFT_WHITE && surface[2][2] == TFT_BLACK);

    clear_surface();
    CHECK(TFT_FillCircle(239, 319, 2, TFT_WHITE));
    CHECK(lit_pixels() == 8u && writes == 3u && surface[319][239] == TFT_WHITE);
    CHECK(TFT_DrawCircle(17, 17, 0, TFT_RED));
    CHECK(lit_pixels() == 9u && surface[17][17] == TFT_RED);
    CHECK(TFT_DrawCircle(10, 10, INT16_MIN, TFT_RED));
    CHECK(TFT_FillCircle(INT16_MIN, INT16_MIN, INT16_MAX, TFT_RED));
    CHECK(lit_pixels() == 9u);
}

static void check_char(int x, int y, char ch)
{
    const uint8_t *const glyph = TFT_Font5x7(ch);
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 6; ++col) {
            const bool ink = row < 7 && col < 5 && (glyph[row] & (1u << (4 - col)));
            CHECK(surface[y + row][x + col] == (ink ? TFT_WHITE : TFT_BLUE));
        }
    }
}

static void test_text(void)
{
    clear_surface();
    CHECK(TFT_DrawString(0, 0, "", TFT_WHITE, TFT_BLUE));
    CHECK(TFT_DrawString(0, 0, NULL, TFT_WHITE, TFT_BLUE));
    CHECK(writes == 0u);
    CHECK(TFT_DrawChar(0, 0, (char)0xff, TFT_WHITE, TFT_BLUE));
    check_char(0, 0, '?');
    CHECK(TFT_DrawChar(-2, -1, 'A', TFT_WHITE, TFT_BLUE));
    CHECK(surface[0][1] == TFT_WHITE && surface[0][3] == TFT_BLUE);
    CHECK(TFT_DrawChar(239, 319, 'X', TFT_WHITE, TFT_BLUE));
    CHECK(surface[319][239] == TFT_WHITE && writes == 3u);

    clear_surface();
    CHECK(TFT_DrawString(234, 0, "AB\nC", TFT_WHITE, TFT_BLUE));
    check_char(234, 0, 'A');
    check_char(234, 8, 'B');
    check_char(234, 16, 'C');
    CHECK(writes == 3u);

    const char *const expected[] = {"-2147483648", "2147483647", "0"};
    const int32_t values[] = {INT32_MIN, INT32_MAX, 0};
    for (size_t i = 0; i < sizeof values / sizeof values[0]; ++i) {
        clear_surface();
        CHECK(TFT_DrawInt(0, 0, values[i], TFT_WHITE, TFT_BLUE));
        CHECK(writes == strlen(expected[i]));
        for (size_t n = 0; n < writes; ++n) {
            check_char((int)n * 6, 0, expected[i][n]);
        }
    }
}

int main(void)
{
    test_driver();
    test_rectangles();
    test_lines();
    test_circles();
    test_text();
    puts("ST7789 protocol, graphics and text checks passed");
    return 0;
}
