#ifndef MONITOR_VIEW_H
#define MONITOR_VIEW_H

#include "pc_monitor_protocol.h"

typedef enum { WAITING, LIVE, OFFLINE } Connection;

bool MonitorView_Draw(const MonitorFrame *old, const MonitorFrame *next, Connection state);

#endif
