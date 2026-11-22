#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <stdbool.h>
#include <stdint.h>

#define BENCHMARK_SAMPLES 5u
#define BENCHMARK_CASES   9u

typedef struct {
    uint32_t pixels;
    uint32_t repeat;
    uint32_t cycles[BENCHMARK_SAMPLES];
} BenchmarkResult;

extern volatile uint32_t g_benchmark_clock_hz;
extern volatile uint32_t g_benchmark_spi_hz;
extern volatile BenchmarkResult g_benchmark_results[BENCHMARK_CASES];

bool Benchmark_Run(void);

#endif
