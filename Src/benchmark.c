#include "benchmark.h"

#include "clock.h"
#include "spi1.h"
#include "st7789.h"
#include "tft_graphics.h"
#include "tft_text.h"
#include "timebase.h"

volatile uint32_t g_benchmark_clock_hz;
volatile uint32_t g_benchmark_spi_hz;
volatile BenchmarkResult g_benchmark_results[BENCHMARK_CASES];

static bool full(void)
{
    return TFT_FillScreen(TFT_RED);
}

static bool block(void)
{
    return TFT_FillRect(10, 10, 100, 100, TFT_BLUE);
}

static bool separate_pixels(void)
{
    for (int16_t y = 10; y < 110; ++y) {
        for (int16_t x = 10; x < 110; ++x) {
            if (!TFT_DrawPixel(x, y, TFT_BLUE)) {
                return false;
            }
        }
    }
    return true;
}

static bool horizontal(void)
{
    return TFT_DrawHLine(10, 10, 100, TFT_CYAN);
}

static bool vertical(void)
{
    return TFT_DrawVLine(10, 10, 100, TFT_CYAN);
}

static bool diagonal(void)
{
    return TFT_DrawLine(10, 10, 109, 109, TFT_CYAN);
}

static const char benchmark_text[] = "STM32 + ST7789";

static bool text(void)
{
    return TFT_DrawString(10, 10, benchmark_text, TFT_WHITE, TFT_BLACK);
}

static bool pixel(void)
{
    return TFT_DrawPixel(10, 10, TFT_YELLOW);
}

typedef struct {
    bool (*draw)(void);
    uint32_t pixels;
    uint32_t repeat;
} BenchmarkCase;

/* Row order is shared with docs/experiments.md. full uses the active panel area. */
static const BenchmarkCase cases[] = {
    {full,               0u, 1u},
    {block,          10000u, 1u},
    {separate_pixels,10000u, 1u},
    {horizontal,       100u, 1u},
    {vertical,         100u, 1u},
    {diagonal,         100u, 1u},
    {text, 6u * 8u * (sizeof benchmark_text - 1u), 1u},
    {pixel,              1u, 100u},
    {pixel,              1u, 1000u},
};

_Static_assert(sizeof cases / sizeof cases[0] == BENCHMARK_CASES, "Update result layout");

bool Benchmark_Run(void)
{
    const uint32_t full_area = (uint32_t)ST7789_GetWidth() * ST7789_GetHeight();
    if (ST7789_GetWidth() < 110u || ST7789_GetHeight() < 110u ||
        !Timebase_EnableCycleCounter()) {
        return false;
    }
    g_benchmark_clock_hz = Clock_CoreHz();
    g_benchmark_spi_hz = SPI1_GetHz();

    for (unsigned i = 0; i < BENCHMARK_CASES; ++i) {
        const BenchmarkCase *const test = &cases[i];
        g_benchmark_results[i].pixels = test->pixels == 0u ? full_area : test->pixels;
        g_benchmark_results[i].repeat = test->repeat;
        for (unsigned sample = 0; sample < BENCHMARK_SAMPLES; ++sample) {
            const uint32_t start = Timebase_ReadCycles();
            for (uint32_t rep = 0; rep < test->repeat; ++rep) {
                if (!test->draw()) {
                    return false;
                }
            }
            g_benchmark_results[i].cycles[sample] = Timebase_ReadCycles() - start;
        }
    }
    return true;
}
