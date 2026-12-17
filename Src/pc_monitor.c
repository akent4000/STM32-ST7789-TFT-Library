#include "pc_monitor.h"

#include "pc_monitor_protocol.h"
#include "pc_monitor_rtt.h"
#include "st7789.h"
#include "monitor_view.h"
#include "timebase.h"

#include <stddef.h>

enum { DEFAULT_ACCENT = 0x66f8, OFFLINE_MS = 8000 };

void PcMonitor_Run(void)
{
    static MonitorParser parser;
    static MonitorFrame frames[2];
    MonitorFrame *current = &frames[0];
    MonitorFrame *pending = &frames[1];
    Connection state = WAITING;
    current->accent = DEFAULT_ACCENT;
    uint32_t updated = 0;

    if (ST7789_GetWidth() < 240u || ST7789_GetHeight() < 320u ||
        !MonitorView_Draw(NULL, current, WAITING)) {
        return;
    }

    for (;;) {
        uint8_t byte;
        if (MonitorRtt_Read(&byte) && MonitorParser_Push(&parser, byte, pending)) {
            if (!MonitorView_Draw(state == LIVE ? current : NULL, pending, LIVE)) return;
            MonitorFrame *old = current;
            current = pending;
            pending = old;
            state = LIVE;
            updated = Timebase_NowMs();
            MonitorRtt_Write(MONITOR_ACK);
        } else if (state == LIVE && Timebase_NowMs() - updated >= OFFLINE_MS) {
            pending->accent = current->accent;
            if (!MonitorView_Draw(current, pending, OFFLINE)) {
                return;
            }
            state = OFFLINE;
        }
    }
}
