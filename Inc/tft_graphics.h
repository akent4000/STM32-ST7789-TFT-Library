#ifndef TFT_GRAPHICS_H
#define TFT_GRAPHICS_H

#include <stdbool.h>
#include <stdint.h>

#define TFT_BLACK   0x0000u
#define TFT_WHITE   0xffffu
#define TFT_RED     0xf800u
#define TFT_GREEN   0x07e0u
#define TFT_BLUE    0x001fu
#define TFT_YELLOW  0xffe0u
#define TFT_CYAN    0x07ffu
#define TFT_MAGENTA 0xf81fu

/* Clipped or empty operations succeed. A false result indicates a write failure. */
uint16_t TFT_RGB565(uint8_t r, uint8_t g, uint8_t b);
bool TFT_DrawPixel(int16_t x, int16_t y, uint16_t color);
bool TFT_DrawHLine(int16_t x, int16_t y, int16_t w, uint16_t color);
bool TFT_DrawVLine(int16_t x, int16_t y, int16_t h, uint16_t color);
bool TFT_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
bool TFT_DrawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
bool TFT_FillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
bool TFT_DrawCircle(int16_t cx, int16_t cy, int16_t radius, uint16_t color);
bool TFT_FillCircle(int16_t cx, int16_t cy, int16_t radius, uint16_t color);
bool TFT_FillScreen(uint16_t color);

#endif
