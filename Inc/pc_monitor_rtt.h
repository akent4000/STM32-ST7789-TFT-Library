#ifndef PC_MONITOR_RTT_H
#define PC_MONITOR_RTT_H

#include <stdbool.h>
#include <stdint.h>

bool MonitorRtt_Read(uint8_t *byte);
void MonitorRtt_Write(uint8_t byte);

#endif
