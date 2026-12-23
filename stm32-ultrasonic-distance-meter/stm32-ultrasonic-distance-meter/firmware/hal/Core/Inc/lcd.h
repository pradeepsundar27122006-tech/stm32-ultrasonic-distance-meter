#ifndef LCD_H
#define LCD_H

#include "main.h"

/* ------------------------------------------------------------------
   Pin map. Each macro is defined only if CubeMX (main.h) has not
   already defined it, so this works with or without CubeMX labels.
   ------------------------------------------------------------------ */
#ifndef TRIG_Pin
#define TRIG_Pin          GPIO_PIN_1
#endif
#ifndef TRIG_GPIO_Port
#define TRIG_GPIO_Port    GPIOA
#endif

#ifndef LCD_RS_Pin
#define LCD_RS_Pin        GPIO_PIN_10
#endif
#ifndef LCD_RS_GPIO_Port
#define LCD_RS_GPIO_Port  GPIOB
#endif

#ifndef LCD_E_Pin
#define LCD_E_Pin         GPIO_PIN_11
#endif
#ifndef LCD_E_GPIO_Port
#define LCD_E_GPIO_Port   GPIOB
#endif

#ifndef LCD_D4_Pin
#define LCD_D4_Pin        GPIO_PIN_12
#endif
#ifndef LCD_D4_GPIO_Port
#define LCD_D4_GPIO_Port  GPIOB
#endif

#ifndef LCD_D5_Pin
#define LCD_D5_Pin        GPIO_PIN_13
#endif
#ifndef LCD_D5_GPIO_Port
#define LCD_D5_GPIO_Port  GPIOB
#endif

#ifndef LCD_D6_Pin
#define LCD_D6_Pin        GPIO_PIN_14
#endif
#ifndef LCD_D6_GPIO_Port
#define LCD_D6_GPIO_Port  GPIOB
#endif

#ifndef LCD_D7_Pin
#define LCD_D7_Pin        GPIO_PIN_15
#endif
#ifndef LCD_D7_GPIO_Port
#define LCD_D7_GPIO_Port  GPIOB
#endif

void delay_us(uint16_t us);                    /* wait using TIM2 counter (1 tick = 1 us) */
void LCD_Init(void);                           /* HD44780 start-up sequence, 4-bit mode   */
void LCD_Clear(void);                          /* erase the screen                        */
void LCD_SetCursor(uint8_t row, uint8_t col);  /* row 0..1, col 0..15                     */
void LCD_Print(const char *str);               /* print a text string                     */

#endif /* LCD_H */
