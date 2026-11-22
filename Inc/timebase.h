#ifndef TIMEBASE_H
#define TIMEBASE_H

#include <stdbool.h>
#include <stdint.h>

bool Timebase_Init(uint32_t core_hz);
uint32_t Timebase_NowMs(void);
void Timebase_DelayMs(uint32_t duration_ms);
bool Timebase_EnableCycleCounter(void);
uint32_t Timebase_ReadCycles(void);

#endif
