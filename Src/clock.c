#include "clock.h"

#include "board_config.h"

#if BOARD_CLOCK_60MHZ
#define BOARD_CORE_HZ 60000000u
#else
#define BOARD_CORE_HZ BOARD_HSI_HZ
#endif

extern const uint32_t g_pfnVectors[];

static bool wait_for_clock(volatile const uint32_t *reg, uint32_t mask, uint32_t value)
{
    /* The timebase is not running yet. Bound the number of register reads. */
    for (uint32_t attempts = 0; attempts < 100000u; ++attempts) {
        if ((*reg & mask) == value) {
            return true;
        }
    }
    return false;
}

bool Clock_Init(void)
{
    RCC_CR |= RCC_CR_HSION;
    if (!wait_for_clock(&RCC_CR, RCC_CR_HSIRDY, RCC_CR_HSIRDY)) {
        return false;
    }

    /* Switch to HSI before removing Flash wait states or changing divisors. */
    RCC_CFGR &= ~RCC_CFGR_SW;
    if (!wait_for_clock(&RCC_CFGR, RCC_CFGR_SWS, 0u)) {
        return false;
    }
    RCC_CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);

#if BOARD_CLOCK_60MHZ
    RCC_CR |= RCC_CR_HSEON;
    RCC_CR &= ~RCC_CR_PLLON;
    if (!wait_for_clock(&RCC_CR, RCC_CR_HSERDY | RCC_CR_PLLRDY, RCC_CR_HSERDY)) {
        return false;
    }

    /* HSE 8 MHz / 2 × 15. HCLK and APB2 run at 60 MHz, APB1 at 30 MHz. */
    FLASH_ACR = (FLASH_ACR & ~FLASH_LATENCY) | FLASH_LATENCY_2WS | FLASH_PRFTBE;
    RCC_CFGR = (RCC_CFGR & ~RCC_CFGR_PLLMUL) |
               RCC_CFGR_PLLSRC_HSE | RCC_CFGR_PLLXTPRE_DIV2 |
               RCC_CFGR_PLLMUL15 | RCC_CFGR_PPRE1_DIV2;
    RCC_CR |= RCC_CR_PLLON;
    if (!wait_for_clock(&RCC_CR, RCC_CR_PLLRDY, RCC_CR_PLLRDY)) {
        return false;
    }
    RCC_CFGR |= RCC_CFGR_SW_PLL;
    if (!wait_for_clock(&RCC_CFGR, RCC_CFGR_SWS, RCC_CFGR_SWS_PLL)) {
        return false;
    }
#else
    FLASH_ACR &= ~FLASH_LATENCY;
#endif

    SCB_VTOR = (uint32_t)(uintptr_t)g_pfnVectors;
    __asm__ volatile ("dsb\n\tisb" ::: "memory");
    return true;
}

/* Frequencies are nominal and valid after Clock_Init succeeds. */
uint32_t Clock_CoreHz(void)
{
    return BOARD_CORE_HZ;
}

uint32_t Clock_Pclk2Hz(void)
{
    return BOARD_CORE_HZ;
}
