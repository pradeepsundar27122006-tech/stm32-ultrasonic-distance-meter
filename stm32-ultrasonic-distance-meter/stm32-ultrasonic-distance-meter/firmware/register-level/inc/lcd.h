#ifndef LCD_H
#define LCD_H

#include <stdint.h>

/* Provided by main.c (uses the TIM2 counter, 1 tick = 1 us). */
void delay_us(uint16_t us);

void delay_ms(uint16_t ms);                    /* ms delay built from delay_us      */
void LCD_Init(void);                           /* GPIOB setup + HD44780 start-up    */
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);  /* row 0..1, col 0..15               */
void LCD_Print(const char *str);

#endif /* LCD_H */
