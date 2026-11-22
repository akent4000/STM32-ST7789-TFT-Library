#ifndef USART1_H
#define USART1_H

#include <stdbool.h>
#include <stdint.h>

void USART1_Init(uint32_t apb2_hz);
bool USART1_Read(uint8_t *byte);
void USART1_Write(uint8_t byte);

#endif
