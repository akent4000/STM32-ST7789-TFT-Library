#ifndef TFT_TEXT_H
#define TFT_TEXT_H

#include <stdbool.h>
#include <stdint.h>

bool TFT_DrawChar(int16_t x, int16_t y, char ch, uint16_t fg, uint16_t bg);
bool TFT_DrawString(int16_t x, int16_t y, const char *text, uint16_t fg, uint16_t bg);
bool TFT_DrawInt(int16_t x, int16_t y, int32_t value, uint16_t fg, uint16_t bg);

#endif
