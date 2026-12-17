#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "monitor_view.h"
#include "st7789.h"

static unsigned area, strips;
uint16_t ST7789_GetWidth(void) { return 240; }
uint16_t ST7789_GetHeight(void) { return 320; }
bool ST7789_SetAddressWindow(uint16_t x, uint16_t y, uint16_t r, uint16_t b) {
    assert(x <= r && r < 240 && y <= b && b < 320);
    area = (r - x + 1) * (b - y + 1);
    return true;
}
bool ST7789_WritePixels(const uint16_t *p, uint32_t n) {
    assert(p && n == area);
    if (n == 8 * 83) ++strips;
    return true;
}
bool ST7789_WriteColorRepeat(uint16_t c, uint32_t n) {
    (void)c;
    assert(n == area);
    return true;
}

static bool receive(const char *s, MonitorFrame *f) {
    MonitorParser parser = {0};
    bool ok = false;
    while (*s) ok = MonitorParser_Push(&parser, *s++, f);
    return ok;
}

int main(void) {
    FILE *file = fopen("build/packet.txt", "rb");
    char packet[128] = {0};
    assert(file && fread(packet, 1, sizeof packet, file) == 95);
    fclose(file);
    MonitorFrame f = {0};
    assert(receive(packet, &f) && f.accent == 0xf800 && f.rows[0].bar == 23);
    assert(!memcmp(f.rows[5].value, "  12:34:56", 10));
    packet[14] ^= 1;
    assert(!receive(packet, &f));
    assert(!receive("@10000\n", &f));
    file = fopen("build/swapped.txt", "rb");
    assert(file && fread(packet, 1, sizeof packet, file) == 95);
    fclose(file);
    MonitorFrame rejected;
    assert(!receive(packet, &rejected));
    assert(MonitorView_Draw(NULL, &f, WAITING));
    assert(MonitorView_Draw(NULL, &f, LIVE) && strips == 25);
    assert(MonitorView_Draw(&f, &f, LIVE) && strips == 50);
    assert(MonitorView_Draw(&f, &f, OFFLINE) && strips == 50);
    assert(MonitorView_Draw(NULL, &f, LIVE) && strips == 75);
    puts("PASS: C# to C frame, fixed order, CRC, continuous updates, offline, reconnect");
}
