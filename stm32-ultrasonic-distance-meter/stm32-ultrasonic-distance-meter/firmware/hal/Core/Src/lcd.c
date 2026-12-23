#include "lcd.h"

extern TIM_HandleTypeDef htim2;   /* defined in main.c by CubeMX */

#define LCD_CMD   0
#define LCD_DATA  1

/* Wait 'us' microseconds using TIM2 (1 tick = 1 us). Max 65535 us.
   TIM2 must already be running. 16-bit subtraction is wrap-safe. */
void delay_us(uint16_t us)
{
    uint16_t start = (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);
    while ((uint16_t)(__HAL_TIM_GET_COUNTER(&htim2) - start) < us)
    {
        /* wait */
    }
}

/* Pulse E high then low so the LCD latches the data pins. */
static void lcd_pulse_enable(void)
{
    HAL_GPIO_WritePin(LCD_E_GPIO_Port, LCD_E_Pin, GPIO_PIN_SET);
    delay_us(2);                         /* E high >= 450 ns required */
    HAL_GPIO_WritePin(LCD_E_GPIO_Port, LCD_E_Pin, GPIO_PIN_RESET);
    delay_us(50);                        /* most commands need ~40 us */
}

/* Put 4 bits on D4..D7, then pulse E. */
static void lcd_write_nibble(uint8_t nibble)
{
    HAL_GPIO_WritePin(LCD_D4_GPIO_Port, LCD_D4_Pin, (nibble & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D5_GPIO_Port, LCD_D5_Pin, (nibble & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D6_GPIO_Port, LCD_D6_Pin, (nibble & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D7_GPIO_Port, LCD_D7_Pin, (nibble & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    lcd_pulse_enable();
}

/* Send a full byte as two nibbles, high nibble first. */
static void lcd_send(uint8_t value, uint8_t rs)
{
    HAL_GPIO_WritePin(LCD_RS_GPIO_Port, LCD_RS_Pin, rs ? GPIO_PIN_SET : GPIO_PIN_RESET);
    lcd_write_nibble(value >> 4);        /* upper 4 bits */
    lcd_write_nibble(value & 0x0F);      /* lower 4 bits */
}

void LCD_Init(void)
{
    HAL_Delay(50);                       /* LCD needs >40 ms after power-up */

    HAL_GPIO_WritePin(LCD_RS_GPIO_Port, LCD_RS_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_E_GPIO_Port,  LCD_E_Pin,  GPIO_PIN_RESET);

    /* "Initialize by instruction" sequence from the HD44780 datasheet */
    lcd_write_nibble(0x03);  HAL_Delay(5);   /* wait > 4.1 ms  */
    lcd_write_nibble(0x03);  delay_us(150);  /* wait > 100 us  */
    lcd_write_nibble(0x03);  delay_us(150);
    lcd_write_nibble(0x02);  delay_us(150);  /* switch to 4-bit mode */

    lcd_send(0x28, LCD_CMD);   /* 4-bit, 2 lines, 5x8 font */
    lcd_send(0x0C, LCD_CMD);   /* display ON, cursor OFF   */
    lcd_send(0x06, LCD_CMD);   /* cursor moves right       */
    LCD_Clear();
}

void LCD_Clear(void)
{
    lcd_send(0x01, LCD_CMD);
    HAL_Delay(2);                        /* clear needs 1.52 ms */
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t address = (row == 0) ? 0x00 : 0x40;
    address += col;
    lcd_send(0x80 | address, LCD_CMD);
}

void LCD_Print(const char *str)
{
    while (*str)
    {
        lcd_send((uint8_t)*str, LCD_DATA);
        str++;
    }
}
