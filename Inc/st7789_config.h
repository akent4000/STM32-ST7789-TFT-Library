#ifndef ST7789_CONFIG_H
#define ST7789_CONFIG_H

#define ST7789_GRAM_WIDTH     240u
#define ST7789_GRAM_HEIGHT    320u
#define ST7789_PANEL_WIDTH    240u
#define ST7789_PANEL_HEIGHT   320u

#define ST7789_MADCTL_MY      0x80u
#define ST7789_MADCTL_MX      0x40u
#define ST7789_MADCTL_MV      0x20u
#define ST7789_MADCTL_BGR     0x08u

#ifndef ST7789_COLOR_ORDER_BGR
#define ST7789_COLOR_ORDER_BGR 0
#endif
#ifndef ST7789_INVERT_COLORS
#define ST7789_INVERT_COLORS  1
#endif
#define ST7789_DEFAULT_ROTATION 0u

/* Per rotation: MADCTL orientation flags, X offset, Y offset. */
#define ST7789_ROTATIONS {                                        \
    { 0u,                                   0u, 0u },             \
    { ST7789_MADCTL_MX | ST7789_MADCTL_MV,  0u, 0u },             \
    { ST7789_MADCTL_MX | ST7789_MADCTL_MY,  0u, 0u },             \
    { ST7789_MADCTL_MY | ST7789_MADCTL_MV,  0u, 0u },             \
}

#define ST7789_RESET_SETTLE_MS  10u
#define ST7789_RESET_LOW_MS     20u
#define ST7789_RESET_READY_MS   120u
#define ST7789_SWRESET_WAIT_MS  150u
#define ST7789_SLEEP_OUT_MS     120u
#define ST7789_DISPLAY_ON_MS    20u
#define ST7789_USE_SWRESET      0

#endif
