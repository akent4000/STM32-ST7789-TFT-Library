#include "clock.h"

#include "board_config.h"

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
    FLASH_ACR &= ~FLASH_LATENCY;

    SCB_VTOR = (uint32_t)(uintptr_t)g_pfnVectors;
    __asm__ volatile ("dsb\n\tisb" ::: "memory");
    return true;
}

/* Frequencies are nominal and valid after Clock_Init succeeds. */
uint32_t Clock_CoreHz(void)
{
    return BOARD_HSI_HZ;
}

uint32_t Clock_Pclk2Hz(void)
{
    return BOARD_HSI_HZ;
}
