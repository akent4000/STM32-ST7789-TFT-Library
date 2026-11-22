#include "pc_monitor_protocol.h"

enum { HEADER_WIDTH = 5, CHECKSUM_WIDTH = 4, ROW_WIDTH = 4 + MONITOR_VALUE_WIDTH };

static int32_t read_hex4(const char *text)
{
    int32_t value = 0;
    for (unsigned i = 0; i < 4u; ++i) {
        const char ch = text[i];
        if (ch >= '0' && ch <= '9') {
            value = value * 16 + ch - '0';
        } else if (ch >= 'A' && ch <= 'F') {
            value = value * 16 + ch - 'A' + 10;
        } else {
            return -1;
        }
    }
    return value;
}

static uint16_t crc16(const char *text, unsigned size)
{
    uint16_t crc = 0xffffu;
    for (unsigned i = 0; i < size; ++i) {
        crc ^= (uint16_t)((uint8_t)text[i] << 8);
        for (unsigned bit = 0; bit < 8u; ++bit) {
            const uint16_t polynomial = (crc & 0x8000u) != 0u ? 0x1021u : 0u;
            crc = (uint16_t)((crc << 1) ^ polynomial);
        }
    }
    return crc;
}

static int read_bar(const char *text)
{
    if (text[0] == '-' && text[1] == '-' && text[2] == '-') {
        return MONITOR_NO_BAR;
    }
    int value = 0;
    for (unsigned i = 0; i < 3u; ++i) {
        if (text[i] < '0' || text[i] > '9') {
            return -1;
        }
        value = value * 10 + text[i] - '0';
    }
    return value <= 100 ? value : -1;
}

static bool decode(const MonitorParser *parser, MonitorFrame *frame)
{
    const char *body = parser->body;
    if (parser->used < HEADER_WIDTH + CHECKSUM_WIDTH || body[0] != '1') {
        return false;
    }
    const unsigned payload = parser->used - CHECKSUM_WIDTH;
    const unsigned row_bytes = payload - HEADER_WIDTH;
    const int32_t accent = read_hex4(body + 1);
    if (row_bytes % ROW_WIDTH != 0u || accent < 0 ||
        read_hex4(body + payload) != crc16(body, payload)) {
        return false;
    }

    frame->accent = (uint16_t)accent;
    frame->count = (uint8_t)(row_bytes / ROW_WIDTH);
    unsigned seen = 0;
    for (unsigned i = 0; i < frame->count; ++i) {
        const char *row = body + HEADER_WIDTH + i * ROW_WIDTH;
        const unsigned metric = (unsigned)(row[0] - '0');
        const int bar = read_bar(row + 1);
        if (metric >= MONITOR_METRIC_COUNT || (seen & (1u << metric)) != 0u || bar < 0) {
            return false;
        }
        seen |= 1u << metric;
        frame->rows[i].metric = (uint8_t)metric;
        frame->rows[i].bar = (uint8_t)bar;
        for (unsigned col = 0; col < MONITOR_VALUE_WIDTH; ++col) {
            frame->rows[i].value[col] = row[4u + col];
        }
    }
    return true;
}

bool MonitorParser_Push(MonitorParser *parser, uint8_t byte, MonitorFrame *frame)
{
    if (byte == '@') {
        parser->receiving = true;
        parser->used = 0;
    } else if (parser->receiving) {
        if (byte == '\n') {
            parser->receiving = false;
            return decode(parser, frame);
        }
        if (parser->used == MONITOR_BODY_MAX || byte < ' ' || byte > '~') {
            parser->receiving = false;
        } else {
            parser->body[parser->used++] = (char)byte;
        }
    }
    return false;
}
