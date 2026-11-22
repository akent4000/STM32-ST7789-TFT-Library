#include "pc_monitor_protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static unsigned receive(MonitorParser *parser, MonitorFrame *frame, const char *bytes)
{
    unsigned accepted = 0;
    for (; *bytes != '\0'; ++bytes) {
        if (MonitorParser_Push(parser, (uint8_t)*bytes, frame)) {
            ++accepted;
        }
    }
    return accepted;
}

int main(void)
{
    MonitorParser parser = {0};
    MonitorFrame frame;
    CHECK(receive(&parser, &frame, "junk\n@1F8005---  15:24:") == 0);
    CHECK(receive(&parser, &frame, "000099       99%47E8\n") == 1);
    CHECK(frame.accent == 0xf800 && frame.count == 2);
    CHECK(frame.rows[0].metric == 5 && frame.rows[0].bar == MONITOR_NO_BAR);
    CHECK(memcmp(frame.rows[0].value, "  15:24:00", MONITOR_VALUE_WIDTH) == 0);
    CHECK(frame.rows[1].metric == 0 && frame.rows[1].bar == 99);
    CHECK(memcmp(frame.rows[1].value, "       99%", MONITOR_VALUE_WIDTH) == 0);

    CHECK(receive(&parser, &frame, "@166F8DBF6\n") == 0); /* Bad checksum. */
    CHECK(receive(&parser, &frame, "@166F80100      100%0100      100%54A5\n") == 0); /* Duplicate ID. */
    CHECK(receive(&parser, &frame, "@100002101      101%68C9\n") == 0); /* Percentage out of range. */
    CHECK(receive(&parser, &frame, "@100006---        --E0E4\n") == 0); /* Unknown metric. */

    /* A start marker restores framing after a truncated or oversized packet. */
    CHECK(receive(&parser, &frame, "@1F800@166F8DBF7\n") == 1);
    CHECK(frame.accent == 0x66f8 && frame.count == 0);
    CHECK(!MonitorParser_Push(&parser, '@', &frame));
    for (unsigned i = 0; i <= MONITOR_BODY_MAX; ++i) {
        CHECK(!MonitorParser_Push(&parser, 'A', &frame));
    }
    CHECK(receive(&parser, &frame, "\n@166F8DBF7\n") == 1);

    /* Line errors signaled by a zero byte invalidate the partial packet. */
    CHECK(receive(&parser, &frame, "@166F8") == 0);
    CHECK(!MonitorParser_Push(&parser, 0, &frame));
    CHECK(receive(&parser, &frame, "DBF7\n@166F8DBF7\n") == 1);
    puts("PC monitor packet parsing checks passed");
    return EXIT_SUCCESS;
}
