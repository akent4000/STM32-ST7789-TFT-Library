#ifndef STM32F103_REGS_H
#define STM32F103_REGS_H

#include <stdint.h>

/* Register addresses and fields used by this firmware. See ST RM0008. */
#define MMIO32(address) (*(volatile uint32_t *)(uintptr_t)(address))

#define RCC_CR          MMIO32(0x40021000u)
#define RCC_CFGR        MMIO32(0x40021004u)
#define RCC_APB2RSTR    MMIO32(0x4002100cu)
#define RCC_APB2ENR     MMIO32(0x40021018u)
#define RCC_CR_HSION    (1u << 0)
#define RCC_CR_HSIRDY   (1u << 1)
#define RCC_CFGR_SW     (3u << 0)
#define RCC_CFGR_SWS    (3u << 2)
#define RCC_CFGR_HPRE   (15u << 4)
#define RCC_CFGR_PPRE1  (7u << 8)
#define RCC_CFGR_PPRE2  (7u << 11)
#define RCC_IOPAEN      (1u << 2)
#define RCC_IOPBEN      (1u << 3)
#define RCC_SPI1EN      (1u << 12)
#define RCC_SPI1RST     (1u << 12)
#define RCC_USART1EN    (1u << 14)
#define RCC_USART1RST   (1u << 14)

#define FLASH_ACR       MMIO32(0x40022000u)
#define FLASH_LATENCY   (7u << 0)
#define SCB_VTOR        MMIO32(0xe000ed08u)

#define GPIOA_BASE      0x40010800u
#define GPIOB_BASE      0x40010c00u
#define GPIO_CRL(port)  MMIO32((port) + 0x00u)
#define GPIO_CRH(port)  MMIO32((port) + 0x04u)
#define GPIO_BSRR(port) MMIO32((port) + 0x10u)

#define SPI1_CR1        MMIO32(0x40013000u)
#define SPI1_SR         MMIO32(0x40013008u)
#define SPI1_DR         MMIO32(0x4001300cu)
#define SPI_CR1_CPHA    (1u << 0)
#define SPI_CR1_CPOL    (1u << 1)
#define SPI_CR1_MSTR    (1u << 2)
#define SPI_CR1_BR_SHIFT 3u
#define SPI_CR1_SPE     (1u << 6)
#define SPI_CR1_SSI     (1u << 8)
#define SPI_CR1_SSM     (1u << 9)
#define SPI_CR1_BIDIOE  (1u << 14)
#define SPI_CR1_BIDIMODE (1u << 15)
#define SPI_SR_TXE      (1u << 1)
#define SPI_SR_MODF     (1u << 5)
#define SPI_SR_BSY      (1u << 7)

#define USART1_SR       MMIO32(0x40013800u)
#define USART1_DR       MMIO32(0x40013804u)
#define USART1_BRR      MMIO32(0x40013808u)
#define USART1_CR1      MMIO32(0x4001380cu)
#define USART_SR_ERRORS 0x0fu
#define USART_SR_RXNE   (1u << 5)
#define USART_SR_TXE    (1u << 7)
#define USART_CR1_RE    (1u << 2)
#define USART_CR1_TE    (1u << 3)
#define USART_CR1_RXNEIE (1u << 5)
#define USART_CR1_UE    (1u << 13)
#define NVIC_ISER(index) MMIO32(0xe000e100u + 4u * (index))

#define SYST_CSR        MMIO32(0xe000e010u)
#define SYST_RVR        MMIO32(0xe000e014u)
#define SYST_CVR        MMIO32(0xe000e018u)
#define SYST_ENABLE     (1u << 0)
#define SYST_TICKINT    (1u << 1)
#define SYST_CLKSOURCE  (1u << 2)

#define DEMCR           MMIO32(0xe000edfcu)
#define DEMCR_TRCENA    (1u << 24)
#define DWT_CTRL        MMIO32(0xe0001000u)
#define DWT_CYCCNT      MMIO32(0xe0001004u)
#define DWT_NOCYCCNT    (1u << 25)
#define DWT_CYCCNTENA   (1u << 0)

#endif
