#include "timebase.h"

#include "stm32f103_regs.h"

static volatile uint32_t milliseconds;

bool Timebase_Init(uint32_t core_hz)
{
    const uint32_t cycles_per_ms = core_hz / 1000u;
    if (cycles_per_ms == 0u || cycles_per_ms > (1u << 24) || core_hz % 1000u != 0u) {
        return false;
    }

    SYST_CSR = 0u;
    SYST_RVR = cycles_per_ms - 1u;
    SYST_CVR = 0u;
    milliseconds = 0u;
    SYST_CSR = SYST_CLKSOURCE | SYST_TICKINT | SYST_ENABLE;
    return true;
}

void SysTick_Handler(void)
{
    ++milliseconds;
}

uint32_t Timebase_NowMs(void)
{
    return milliseconds;
}

void Timebase_DelayMs(uint32_t duration_ms)
{
    if (duration_ms == 0u) {
        return;
    }

    /* The starting tick may already have partly elapsed. Wait one extra tick. */
    uint32_t start = Timebase_NowMs();
    while (Timebase_NowMs() == start) {
    }
    start = Timebase_NowMs();
    while (Timebase_NowMs() - start < duration_ms) {
    }
}

bool Timebase_EnableCycleCounter(void)
{
    DEMCR |= DEMCR_TRCENA;
    if ((DWT_CTRL & DWT_NOCYCCNT) != 0u) {
        return false;
    }
    DWT_CYCCNT = 0u;
    DWT_CTRL |= DWT_CYCCNTENA;
    __asm__ volatile ("dsb\n\tisb" ::: "memory");
    return DWT_CYCCNT != 0u;
}

uint32_t Timebase_ReadCycles(void)
{
    return DWT_CYCCNT;
}
