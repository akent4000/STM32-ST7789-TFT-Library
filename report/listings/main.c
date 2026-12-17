#include "board.h"
#include "st7789.h"
#if defined(TFT_DEMO) == defined(TFT_MONITOR)
#error "Select exactly one firmware mode"
#endif

#ifdef TFT_DEMO
#include "tft_graphics.h"
#include "demo.h"
#else
#include "pc_monitor.h"
#endif

#include <stdint.h>

/* Read via SWD when diagnosing startup. */
volatile uint32_t g_app_status;

static uint32_t init_display(void)
{
    if (!Board_Init()) {
        return 0xe1u;
    }
    g_app_status = 1u;
    if (!ST7789_Init()) {
        return 0xe2u;
    }
    g_app_status = 2u;

#ifdef TFT_DEMO
    if (!TFT_FillScreen(TFT_RED)) {
        return 0xe3u;
    }
#endif
    return 3u;
}

int main(void)
{
    g_app_status = init_display();
#ifdef TFT_DEMO
    if (g_app_status == 3u) {
        bool text_page = false;
        if (Demo_ShowColors()) {
            while (Demo_ShowPage(text_page)) {
                g_app_status = text_page ? 5u : 4u;
                text_page = !text_page;
            }
        }
        g_app_status = 0xe4u;
    }
#else
    if (g_app_status == 3u) {
        g_app_status = 4u;
        PcMonitor_Run();
        g_app_status = 0xe6u;
    }
#endif

    for (;;) {
        /* Keep the core clocked so SWD can attach after an error. */
        __asm__ volatile ("nop");
    }
}
