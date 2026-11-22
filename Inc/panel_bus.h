#ifndef PANEL_BUS_H
#define PANEL_BUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void PanelBus_Reset(bool high);
void PanelBus_Begin(void);
bool PanelBus_SelectData(void);
bool PanelBus_WriteByte(uint8_t value);
bool PanelBus_Write(const uint8_t *bytes, size_t count);
bool PanelBus_WriteColorRepeat(uint16_t color, uint32_t count);
bool PanelBus_WritePixels(const uint16_t *pixels, uint32_t count);
bool PanelBus_End(bool written);

#endif
