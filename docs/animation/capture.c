/* Host-side RGB565 display for the original drawing functions. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "demo.h"
#include "monitor_view.h"
#include "st7789.h"
#include "timebase.h"

static uint16_t screen[320][240];
static unsigned x0, y0, width, area, tick;
static FILE *stream;
uint16_t ST7789_GetWidth(void) { return 240; }
uint16_t ST7789_GetHeight(void) { return 320; }
bool ST7789_SetAddressWindow(uint16_t x, uint16_t y, uint16_t r, uint16_t b) {
    assert(x <= r && r < 240 && y <= b && b < 320);
    x0 = x; y0 = y; width = r-x+1; area = width*(b-y+1);
    return true;
}
static bool write_block(const uint16_t *pixels, uint16_t color, unsigned n) {
    assert(n <= area);
    for (unsigned i=0; i<n; ++i)
        screen[y0+i/width][x0+i%width] = pixels ? pixels[i] : color;
    area = 0;
    return true;
}
bool ST7789_WritePixels(const uint16_t *p, uint32_t n) { return write_block(p,0,n); }
bool ST7789_WriteColorRepeat(uint16_t c, uint32_t n) { return write_block(NULL,c,n); }
static void capture(void) {
    if (fwrite(screen, sizeof screen, 1, stream) != 1) abort();
}
void Timebase_DelayMs(uint32_t ms) {
    if (ms == 500 || ++tick % 6 == 1) capture();
}
int main(void) {
    stream = fopen("demo.raw","wb");
    if (!stream || !Demo_ShowPage(false) || !Demo_ShowPage(true)) return 1;
    fclose(stream);
    stream = fopen("monitor.raw","wb");
    if (!stream) return 1;
    const unsigned cpu[] = {27,33,29,39,35,28,30,46,87,56,33,28,39,31,26,63,29,23,37,48,25,31,56,44};
    MonitorFrame prev = {0}, frame = {.accent=0x5ef9};
    for (unsigned t=0; t<49; ++t) {
        unsigned k=t%24;
        unsigned values[]={cpu[k],65+(k/4)%4,57,255,255,255};
        for (int i=0; i<6; ++i) {
            MonitorRow *row=&frame.rows[i];
            row->bar=values[i];
            char s[32];
            if (i<3) snprintf(s,sizeof s,"%9u%%",values[i]);
            if (i==3) snprintf(s,sizeof s,"%4u.%u MB/s",cpu[k]/8,k%10);
            if (i==4) snprintf(s,sizeof s,"%5u KB/s",cpu[k]*8);
            if (i==5) snprintf(s,sizeof s,"  12:48:%02u",t);
            memcpy(row->value,s,MONITOR_VALUE_WIDTH);
        }
        if (!MonitorView_Draw(t ? &prev : NULL,&frame,LIVE)) return 1;
        if (t>=24) capture();
        prev=frame;
    }
    return fclose(stream)!=0;
}
