#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "stm32f103_regs.h"

#define BOARD_HSI_HZ    8000000u
#define BOARD_SPI_MODE  0u
#ifndef BOARD_SPI_DIVISOR
#define BOARD_SPI_DIVISOR 8u
#endif
#define BOARD_SPI_TIMEOUT_MS 5u

#define TFT_CS_PORT     GPIOA_BASE
#define TFT_CS_PIN      4u
#define TFT_SCK_PORT    GPIOA_BASE
#define TFT_SCK_PIN     5u
#define TFT_MOSI_PORT   GPIOA_BASE
#define TFT_MOSI_PIN    7u
#define TFT_DC_PORT     GPIOB_BASE
#define TFT_DC_PIN      0u
#define TFT_RESET_PORT  GPIOB_BASE
#define TFT_RESET_PIN   1u

#endif
