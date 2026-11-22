#include "pc_monitor_rtt.h"

#include <stddef.h>

/* OpenOCD RTT control block ABI for a 32-bit STM32. Debugger and MCU write
 * different offsets in each channel. The MCU can run while SWD accesses SRAM. */
typedef struct {
    const char *name;
    volatile uint8_t *buffer;
    uint32_t size;
    volatile uint32_t write_offset;
    volatile uint32_t read_offset;
    uint32_t flags;
} RttChannel;

typedef struct {
    char id[16];
    uint32_t up_count;
    uint32_t down_count;
    RttChannel up;
    RttChannel down;
} RttControl;

_Static_assert(sizeof(RttChannel) == 24, "RTT channel size");
_Static_assert(offsetof(RttControl, up) == 24, "RTT header size");

static volatile uint8_t up_buffer[64];
static volatile uint8_t down_buffer[512];
static volatile RttControl rtt = {
    .id = "SEGGER RTT",
    .up_count = 1,
    .down_count = 1,
    .up = { .name = "PC Monitor", .buffer = up_buffer, .size = sizeof up_buffer },
    .down = { .name = "PC Monitor", .buffer = down_buffer, .size = sizeof down_buffer }
};

bool MonitorRtt_Read(uint8_t *byte)
{
    const uint32_t offset = rtt.down.read_offset;
    if (offset >= sizeof down_buffer || offset == rtt.down.write_offset) {
        return false;
    }
    *byte = down_buffer[offset];
    rtt.down.read_offset = (offset + 1u) % sizeof down_buffer;
    return true;
}

void MonitorRtt_Write(uint8_t byte)
{
    const uint32_t offset = rtt.up.write_offset;
    const uint32_t next = (offset + 1u) % sizeof up_buffer;
    if (offset < sizeof up_buffer && next != rtt.up.read_offset) {
        up_buffer[offset] = byte;
        rtt.up.write_offset = next;
    }
}
