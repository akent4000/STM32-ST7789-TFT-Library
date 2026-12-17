#ifndef TFT_TEXT_H
#define TFT_TEXT_H

#include <stdbool.h>
#include <stdint.h>

bool TFT_DrawString(int16_t x, int16_t y, const char *text, uint16_t fg, uint16_t bg);
/* Integer scale 1..8, with a 6 x 8 cell at scale 1. */
bool TFT_DrawStringScaled(int16_t x, int16_t y, const char *text, uint8_t scale,
                          uint16_t fg, uint16_t bg);
bool TFT_DrawInt(int16_t x, int16_t y, int32_t value, uint16_t fg, uint16_t bg);

#endif
