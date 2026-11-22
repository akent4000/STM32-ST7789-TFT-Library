#ifndef SPI1_H
#define SPI1_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool SPI1_Init(uint32_t peripheral_hz, uint16_t divisor, uint8_t mode);
uint32_t SPI1_GetHz(void);
bool SPI1_WriteByte(uint8_t value);
bool SPI1_Write(const uint8_t *bytes, size_t count);
bool SPI1_WriteColorRepeat(uint16_t color, uint32_t count);
bool SPI1_WritePixels(const uint16_t *pixels, uint32_t count);
bool SPI1_Flush(void);
void SPI1_Abort(void);

#endif
