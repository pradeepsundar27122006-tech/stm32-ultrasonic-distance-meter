#ifndef REGS_H
#define REGS_H

#include <stdint.h>

/* Every register is a 32-bit location at a fixed address. 'volatile' forces the
   compiler to really read/write it every time. */
#define REG32(addr)   (*(volatile uint32_t *)(addr))

/* ---------------- RCC (reset and clock control) ---------------- */
#define RCC_BASE      0x40021000UL
#define RCC_CR        REG32(RCC_BASE + 0x00)
#define RCC_CFGR      REG32(RCC_BASE + 0x04)
#define RCC_APB2ENR   REG32(RCC_BASE + 0x18)
#define RCC_APB1ENR   REG32(RCC_BASE + 0x1C)

/* ---------------- FLASH interface ---------------- */
#define FLASH_ACR     REG32(0x40022000UL)

/* ---------------- GPIOA ---------------- */
#define GPIOA_BASE    0x40010800UL
#define GPIOA_CRL     REG32(GPIOA_BASE + 0x00)
#define GPIOA_CRH     REG32(GPIOA_BASE + 0x04)
#define GPIOA_BSRR    REG32(GPIOA_BASE + 0x10)

/* ---------------- GPIOB ---------------- */
#define GPIOB_BASE    0x40010C00UL
#define GPIOB_CRL     REG32(GPIOB_BASE + 0x00)
#define GPIOB_CRH     REG32(GPIOB_BASE + 0x04)
#define GPIOB_BSRR    REG32(GPIOB_BASE + 0x10)

/* ---------------- TIM2 ---------------- */
#define TIM2_BASE     0x40000000UL
#define TIM2_CR1      REG32(TIM2_BASE + 0x00)
#define TIM2_DIER     REG32(TIM2_BASE + 0x0C)
#define TIM2_SR       REG32(TIM2_BASE + 0x10)
#define TIM2_EGR      REG32(TIM2_BASE + 0x14)
#define TIM2_CCMR1    REG32(TIM2_BASE + 0x18)
#define TIM2_CCER     REG32(TIM2_BASE + 0x20)
#define TIM2_CNT      REG32(TIM2_BASE + 0x24)
#define TIM2_PSC      REG32(TIM2_BASE + 0x28)
#define TIM2_ARR      REG32(TIM2_BASE + 0x2C)
#define TIM2_CCR1     REG32(TIM2_BASE + 0x34)

/* ---------------- NVIC (Cortex-M3 core) ---------------- */
#define NVIC_ISER0    REG32(0xE000E100UL)
#define TIM2_IRQ_NUM  28u

#endif /* REGS_H */
