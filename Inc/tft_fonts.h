#ifndef TFT_FONTS_H
#define TFT_FONTS_H

#include <stdint.h>

#define TFT_FONT_WIDTH 5
#define TFT_FONT_HEIGHT 7

/* Returns seven row masks. Bit 4 is the leftmost pixel. */
const uint8_t *TFT_Font5x7(char ch);

#endif
