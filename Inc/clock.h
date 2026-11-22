#ifndef CLOCK_H
#define CLOCK_H

#include <stdbool.h>
#include <stdint.h>

bool Clock_Init(void);
uint32_t Clock_CoreHz(void);
uint32_t Clock_Pclk2Hz(void);

#endif
