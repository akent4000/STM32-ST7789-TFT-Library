#include "st7789.h"

#include "panel_bus.h"
#include "st7789_config.h"
#include "timebase.h"

enum {
    SWRESET = 0x01,
    SLPOUT = 0x11,
    INVOFF = 0x20,
    INVON = 0x21,
    DISPON = 0x29,
    CASET = 0x2a,
    RASET = 0x2b,
    RAMWR = 0x2c,
    MADCTL = 0x36,
    COLMOD = 0x3a,
    RGB565_MODE = 0x55
};

typedef struct {
    uint8_t madctl;
    uint16_t x_offset;
    uint16_t y_offset;
} Rotation;

static const Rotation rotations[] = ST7789_ROTATIONS;
static const Rotation *orientation;
static uint16_t width;
static uint16_t height;
static uint32_t window_pixels;
static bool ready;

static bool write_command(uint8_t command, const uint8_t *data, size_t size)
{
    PanelBus_Begin();
    bool success = PanelBus_WriteByte(command);
    if (size != 0u) {
        success = success && PanelBus_SelectData() && PanelBus_Write(data, size);
    }
    return PanelBus_End(success);
}

void ST7789_HardwareReset(void)
{
    ready = false;
    orientation = NULL;
    width = 0u;
    height = 0u;
    window_pixels = 0u;

    PanelBus_Reset(true);
    Timebase_DelayMs(ST7789_RESET_SETTLE_MS);
    PanelBus_Reset(false);
    Timebase_DelayMs(ST7789_RESET_LOW_MS);
    PanelBus_Reset(true);
    Timebase_DelayMs(ST7789_RESET_READY_MS);
}

bool ST7789_SetRotation(uint8_t rotation)
{
    window_pixels = 0u;
    if (!ready || rotation >= sizeof rotations / sizeof rotations[0]) {
        return false;
    }

    const Rotation *next = &rotations[rotation];
    const bool swapped = (next->madctl & ST7789_MADCTL_MV) != 0u;
    const uint16_t next_width = swapped ? ST7789_PANEL_HEIGHT : ST7789_PANEL_WIDTH;
    const uint16_t next_height = swapped ? ST7789_PANEL_WIDTH : ST7789_PANEL_HEIGHT;
    const uint16_t gram_width = swapped ? ST7789_GRAM_HEIGHT : ST7789_GRAM_WIDTH;
    const uint16_t gram_height = swapped ? ST7789_GRAM_WIDTH : ST7789_GRAM_HEIGHT;
    if (next_width == 0u || next_height == 0u ||
        (uint32_t)next->x_offset + next_width > gram_width ||
        (uint32_t)next->y_offset + next_height > gram_height) {
        return false;
    }

    const uint8_t madctl = next->madctl | (ST7789_COLOR_ORDER_BGR ? ST7789_MADCTL_BGR : 0u);
    if (!write_command(MADCTL, &madctl, 1u)) {
        /* The controller may have accepted the byte before SPI timed out. */
        ready = false;
        width = 0u;
        height = 0u;
        return false;
    }
    orientation = next;
    width = next_width;
    height = next_height;
    return true;
}

bool ST7789_Init(void)
{
    ST7789_HardwareReset();
#if ST7789_USE_SWRESET
    if (!write_command(SWRESET, NULL, 0u)) {
        return false;
    }
    Timebase_DelayMs(ST7789_SWRESET_WAIT_MS);
#endif
    if (!write_command(SLPOUT, NULL, 0u)) {
        return false;
    }
    Timebase_DelayMs(ST7789_SLEEP_OUT_MS);

    const uint8_t pixel_format = RGB565_MODE;
    if (!write_command(COLMOD, &pixel_format, 1u)) {
        return false;
    }

    ready = true;
    if (!ST7789_SetRotation(ST7789_DEFAULT_ROTATION) ||
        !write_command(ST7789_INVERT_COLORS ? INVON : INVOFF, NULL, 0u) ||
        !write_command(DISPON, NULL, 0u)) {
        ready = false;
        width = 0u;
        height = 0u;
        return false;
    }
    Timebase_DelayMs(ST7789_DISPLAY_ON_MS);
    return true;
}

uint16_t ST7789_GetWidth(void)
{
    return width;
}

uint16_t ST7789_GetHeight(void)
{
    return height;
}

static bool write_bounds(uint8_t command, uint16_t first, uint16_t last)
{
    const uint8_t data[] = {
        (uint8_t)(first >> 8), (uint8_t)first, (uint8_t)(last >> 8), (uint8_t)last
    };
    return write_command(command, data, sizeof data);
}

bool ST7789_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    window_pixels = 0u;
    if (!ready || x0 > x1 || y0 > y1 || x1 >= width || y1 >= height) {
        return false;
    }

    if (!write_bounds(CASET, x0 + orientation->x_offset, x1 + orientation->x_offset) ||
        !write_bounds(RASET, y0 + orientation->y_offset, y1 + orientation->y_offset)) {
        return false;
    }
    window_pixels = (uint32_t)(x1 - x0 + 1u) * (y1 - y0 + 1u);
    return true;
}

static bool write_pixels(uint16_t color, const uint16_t *pixels, uint32_t count)
{
    if (count == 0u || count > window_pixels) {
        return false;
    }
    window_pixels = 0u;

    PanelBus_Begin();
    const bool written = PanelBus_WriteByte(RAMWR) && PanelBus_SelectData() &&
                         (pixels == NULL ? PanelBus_WriteColorRepeat(color, count) :
                                           PanelBus_WritePixels(pixels, count));
    return PanelBus_End(written);
}

bool ST7789_WriteColorRepeat(uint16_t color, uint32_t count)
{
    return write_pixels(color, NULL, count);
}

bool ST7789_WritePixels(const uint16_t *pixels, uint32_t count)
{
    return pixels != NULL && write_pixels(0u, pixels, count);
}
