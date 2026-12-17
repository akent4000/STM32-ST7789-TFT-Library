#include <assert.h>
#include <stdio.h>
#include "panel_bus.h"
#include "timebase.h"
#include "st7789.h"
#include "tft_graphics.h"

static unsigned windows, bytes, pixels, data;
void Timebase_DelayMs(uint32_t ms) { (void)ms; }
void PanelBus_Reset(bool high) { (void)high; }
void PanelBus_Begin(void) { data=0; }
bool PanelBus_SelectData(void) { data=1; return true; }
bool PanelBus_WriteByte(uint8_t v) {
    if (!data && v==0x2c) ++windows;
    ++bytes;
    return true;
}
bool PanelBus_Write(const uint8_t *p, size_t n) {
    while(n--) PanelBus_WriteByte(*p++);
    return true;
}
bool PanelBus_WriteColorRepeat(uint16_t c, uint32_t n) {
    (void)c; pixels+=n; bytes+=2*n; return true;
}
bool PanelBus_WritePixels(const uint16_t *p, uint32_t n) {
    return PanelBus_WriteColorRepeat(*p,n);
}
bool PanelBus_End(bool ok) { return ok; }
static void result(const char *test, unsigned w, unsigned n) {
    printf("%s,%u,%u,%u,%.6f\n",test,windows,pixels,bytes,bytes*8.0/15000);
    assert(w==windows && n==pixels && bytes==11*w+2*n);
    windows=bytes=pixels=0;
}
int main(void) {
    assert(ST7789_Init());
    windows=bytes=pixels=0;
    puts("case,windows,pixels,bytes,ideal_ms");
    for(int y=0;y<320;y++)
        for(int x=0;x<240;x++) assert(TFT_DrawPixel(x,y,TFT_RED));
    result("pixels",76800,76800);
    for(int y=0;y<320;y++) assert(TFT_DrawHLine(0,y,240,TFT_RED));
    result("rows",320,76800);
    assert(TFT_FillScreen(TFT_RED)); result("screen",1,76800);
    assert(TFT_FillRect(10,20,22,21,TFT_RED)); result("patch",1,462);
    assert(TFT_FillRect(-5,315,12,10,TFT_RED)); result("clip",1,35);
    assert(TFT_FillRect(240,10,12,10,TFT_RED)); result("outside",0,0);
    for(int gap=0;gap<=6;gap++) {
        assert(TFT_FillRect(0,0,6,2,TFT_RED));
        assert(TFT_FillRect(6+gap,0,6,2,TFT_RED));
        result("separate",2,24);
        assert(TFT_FillRect(0,0,12+gap,2,TFT_RED));
        result("merged",1,24+2*gap);
    }
}
