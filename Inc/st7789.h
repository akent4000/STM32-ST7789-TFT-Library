#ifndef ST7789_H
#define ST7789_H

#include <stdbool.h>
#include <stdint.h>

/* All operations run from the foreground with an active board timebase. */
bool ST7789_Init(void);
void ST7789_HardwareReset(void);
bool ST7789_SetRotation(uint8_t rotation);
uint16_t ST7789_GetWidth(void);
uint16_t ST7789_GetHeight(void);

/* Window coordinates are inclusive. A successful window arms one write. */
bool ST7789_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
/* Sends RAMWR and up to the window area in one CS transaction. */
bool ST7789_WriteColorRepeat(uint16_t color, uint32_t count);
bool ST7789_WritePixels(const uint16_t *pixels, uint32_t count);

#endif
