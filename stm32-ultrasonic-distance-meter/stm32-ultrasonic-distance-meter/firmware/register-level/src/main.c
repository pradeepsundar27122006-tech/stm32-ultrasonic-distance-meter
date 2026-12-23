/*
 * Ultrasonic distance meter, register-level (NO HAL)
 * STM32F103C8T6 + HC-SR04 + 16x2 LCD (4-bit)
 *
 * PA0 = Echo (TIM2_CH1, through 1k/2k divider)   PA1 = Trigger
 * PB10 = RS, PB11 = E, PB12..PB15 = D4..D7
 * Clock: HSE 8 MHz x9 = 72 MHz, TIM2 prescaler 71 -> 1 tick = 1 us
 */
#include <stdint.h>
#include "regs.h"
#include "lcd.h"

#define ECHO_TIMEOUT_MS   60u
#define MIN_DIST_X10      20u       /* 2.0 cm   */
#define MAX_DIST_X10      4000u     /* 400.0 cm */

/* Shared with the interrupt handler, so volatile */
volatile uint16_t t1 = 0, t2 = 0;
volatile uint8_t  capture_state = 0;     /* 0 = waiting rising, 1 = waiting falling */
volatile uint8_t  echo_done = 0;

/* ------------------------------------------------------------------ clock */
static int clock_init_72mhz(void)
{
    uint32_t timeout;

    FLASH_ACR |= (1u << 4);              /* prefetch buffer on        */
    FLASH_ACR &= ~0x7u;
    FLASH_ACR |= 0x2u;                   /* 2 wait states             */

    RCC_CR |= (1u << 16);                /* HSEON                     */
    timeout = 100000;
    while (!(RCC_CR & (1u << 17)))       /* wait HSERDY               */
    {
        if (--timeout == 0) return 0;
    }

    RCC_CFGR &= ~(0x7u << 8);
    RCC_CFGR |=  (0x4u << 8);            /* APB1 = HCLK / 2           */

    RCC_CFGR &= ~(0xFu << 18);
    RCC_CFGR |=  (0x7u << 18);           /* PLLMUL = x9               */
    RCC_CFGR &= ~(1u << 17);             /* HSE not divided           */
    RCC_CFGR |=  (1u << 16);             /* PLL source = HSE          */

    RCC_CR |= (1u << 24);                /* PLLON                     */
    timeout = 100000;
    while (!(RCC_CR & (1u << 25)))       /* wait PLLRDY               */
    {
        if (--timeout == 0) return 0;
    }

    RCC_CFGR &= ~0x3u;
    RCC_CFGR |=  0x2u;                   /* SW = PLL                  */
    while (((RCC_CFGR >> 2) & 0x3u) != 0x2u) { }
    return 1;
}

/* ------------------------------------------------------------------ TIM2 */
static void tim2_init_capture(void)
{
    RCC_APB1ENR |= (1u << 0);            /* TIM2 clock on             */

    TIM2_PSC = 71;                       /* 1 MHz tick                */
    TIM2_ARR = 0xFFFF;

    TIM2_CCMR1 &= ~0xFFu;
    TIM2_CCMR1 |=  0x01u;                /* CC1S = 01: input on TI1   */
    TIM2_CCER  &= ~(1u << 1);            /* CC1P = 0: rising edge     */
    TIM2_CCER  |=  (1u << 0);            /* CC1E = 1: capture on      */
    TIM2_DIER  |=  (1u << 1);            /* CC1IE = 1: interrupt      */

    TIM2_EGR |= (1u << 0);               /* UG: load prescaler        */
    TIM2_SR   = 0;
    TIM2_CR1 |= (1u << 0);               /* CEN: start counter        */

    NVIC_ISER0 |= (1u << TIM2_IRQ_NUM);  /* enable TIM2 interrupt     */
}

/* Non-static: lcd.c calls it. Max 65535 us. */
void delay_us(uint16_t us)
{
    uint16_t start = (uint16_t)TIM2_CNT;
    while ((uint16_t)((uint16_t)TIM2_CNT - start) < us) { }
}

void TIM2_IRQHandler(void)
{
    if (TIM2_SR & (1u << 1))                 /* CC1IF set?                  */
    {
        uint16_t value = (uint16_t)TIM2_CCR1;    /* read clears CC1IF       */

        if (capture_state == 0)              /* Echo rising edge            */
        {
            t1 = value;
            TIM2_CCER |= (1u << 1);          /* next: falling edge          */
            capture_state = 1;
        }
        else                                 /* Echo falling edge           */
        {
            t2 = value;
            TIM2_CCER &= ~(1u << 1);         /* next: rising edge           */
            capture_state = 0;
            echo_done = 1;
        }
    }
}

static void trigger_pulse(void)
{
    GPIOA_BSRR = (1u << 1);                  /* PA1 HIGH                    */
    delay_us(10);
    GPIOA_BSRR = (1u << 17);                 /* PA1 LOW                     */
}

/* ------------------------------------------------- text helpers (no printf) */
static uint8_t put_uint(char *p, uint32_t v)
{
    char tmp[10];
    uint8_t n = 0, i;
    do { tmp[n++] = (char)('0' + (v % 10)); v /= 10; } while (v);
    for (i = 0; i < n; i++) p[i] = tmp[n - 1 - i];
    return n;
}

/* Fill a 16-character LCD row (plus end-of-string) padded with spaces. */
static void pad_line(char *buf, uint8_t used)
{
    while (used < 16) buf[used++] = ' ';
    buf[16] = '\0';
}

static void make_distance_line(char *buf, uint32_t d10)
{
    uint8_t i = put_uint(buf, d10 / 10);     /* whole centimetres           */
    buf[i++] = '.';
    buf[i++] = (char)('0' + (d10 % 10));     /* tenth                       */
    buf[i++] = ' ';
    buf[i++] = 'c';
    buf[i++] = 'm';
    pad_line(buf, i);
}

static void make_text_line(char *buf, const char *text)
{
    uint8_t i = 0;
    while (text[i] && i < 16) { buf[i] = text[i]; i++; }
    pad_line(buf, i);
}

/* ------------------------------------------------------------------ main */
int main(void)
{
    char line[17];

    clock_init_72mhz();
    tim2_init_capture();

    RCC_APB2ENR |= (1u << 2);                /* GPIOA clock                 */
    GPIOA_CRL &= ~(0xFu << 0);
    GPIOA_CRL |=  (0x4u << 0);               /* PA0: input floating         */
    GPIOA_CRL &= ~(0xFu << 4);
    GPIOA_CRL |=  (0x2u << 4);               /* PA1: output push-pull 2 MHz */

    LCD_Init();                              /* needs TIM2 running          */
    LCD_SetCursor(0, 0);
    LCD_Print("Distance:");

    while (1)
    {
        uint16_t ms;

        echo_done = 0;
        capture_state = 0;
        TIM2_CCER &= ~(1u << 1);             /* wait for rising edge        */
        TIM2_SR = 0;

        trigger_pulse();

        for (ms = 0; ms < ECHO_TIMEOUT_MS && !echo_done; ms++)
        {
            delay_us(1000);
        }

        if (echo_done)
        {
            uint16_t width = (uint16_t)(t2 - t1);                 /* us, wrap-safe  */
            uint32_t d10   = ((uint32_t)width * 1715UL) / 10000UL;/* tenths of cm   */

            if (d10 < MIN_DIST_X10 || d10 > MAX_DIST_X10)
                make_text_line(line, "Out of range");
            else
                make_distance_line(line, d10);
        }
        else
        {
            make_text_line(line, "No echo");
        }

        LCD_SetCursor(1, 0);
        LCD_Print(line);

        delay_ms(100);                       /* >60 ms between measurements */
    }
}
