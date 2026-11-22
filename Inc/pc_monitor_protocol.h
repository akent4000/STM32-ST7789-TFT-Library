#ifndef PC_MONITOR_PROTOCOL_H
#define PC_MONITOR_PROTOCOL_H

#include <stdbool.h>
#include <stdint.h>

enum {
    MONITOR_METRIC_COUNT = 6,
    MONITOR_VALUE_WIDTH = 10,
    MONITOR_NO_BAR = 255,
    MONITOR_ACK = 6,
    MONITOR_BODY_MAX = 5 + MONITOR_METRIC_COUNT * (4 + MONITOR_VALUE_WIDTH) + 4
};

typedef struct {
    uint8_t metric;
    uint8_t bar;
    char value[MONITOR_VALUE_WIDTH];
} MonitorRow;

typedef struct {
    uint16_t accent;
    uint8_t count;
    MonitorRow rows[MONITOR_METRIC_COUNT];
} MonitorFrame;

typedef struct {
    bool receiving;
    unsigned used;
    char body[MONITOR_BODY_MAX];
} MonitorParser;

/* On false, the output frame may be incomplete and must not be used. */
bool MonitorParser_Push(MonitorParser *parser, uint8_t byte, MonitorFrame *frame);

#endif
