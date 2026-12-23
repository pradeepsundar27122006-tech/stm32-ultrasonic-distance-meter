#include "lcd.h"
#include "regs.h"

/* LCD wiring: RS = PB10, E = PB11, D4..D7 = PB12..PB15 */
#define LCD_RS_BIT    (1u << 10)
#define LCD_E_BIT     (1u << 11)
#define LCD_DATA_SHIFT 12u                    /* D4 is PB12 */

#define LCD_CMD   0
#define LCD_DATA  1

void delay_ms(uint16_t ms)
{
    while (ms--)
    {
        delay_us(1000);
    }
}

/* BSRR: bits 15:0 SET pins, bits 31:16 RESET pins. One write, nothing else is touched. */
static void lcd_rs(uint8_t level)
{
    GPIOB_BSRR = level ? LCD_RS_BIT : (LCD_RS_BIT << 16);
}

static void lcd_e(uint8_t level)
{
    GPIOB_BSRR = level ? LCD_E_BIT : (LCD_E_BIT << 16);
}

static void lcd_pulse_enable(void)
{
    lcd_e(1);
    delay_us(2);                              /* E high >= 450 ns */
    lcd_e(0);
    delay_us(50);                             /* most commands need ~40 us */
}

/* Put 4 bits on PB12..PB15 with ONE BSRR write, then strobe E. */
static void lcd_write_nibble(uint8_t nibble)
{
    uint32_t set_bits   = ((uint32_t)(nibble & 0x0Fu)) << LCD_DATA_SHIFT;       /* pins to make 1 */
    uint32_t reset_bits = ((uint32_t)(~nibble & 0x0Fu)) << LCD_DATA_SHIFT;      /* pins to make 0 */

    GPIOB_BSRR = set_bits | (reset_bits << 16);
    lcd_pulse_enable();
}

static void lcd_send(uint8_t value, uint8_t rs)
{
    lcd_rs(rs);
    lcd_write_nibble(value >> 4);             /* high nibble first */
    lcd_write_nibble(value & 0x0Fu);          /* then low nibble   */
}

void LCD_Init(void)
{
    /* GPIOB clock on (RCC_APB2ENR bit 3 = IOPBEN) */
    RCC_APB2ENR |= (1u << 3);

    /* PB10..PB15 -> output push-pull 2 MHz = 0010 in each 4-bit field of CRH.
       Fields: PB10 = bits 11:8 ... PB15 = bits 31:28. Keep bits 7:0 (PB8, PB9) untouched. */
    GPIOB_CRH = (GPIOB_CRH & 0x000000FFu) | 0x22222200u;

    /* Start with every LCD line LOW */
    GPIOB_BSRR = (LCD_RS_BIT | LCD_E_BIT | (0xFu << LCD_DATA_SHIFT)) << 16;

    delay_ms(50);                             /* >40 ms after power-up */

    /* HD44780 "initialize by instruction" */
    lcd_write_nibble(0x03);  delay_ms(5);
    lcd_write_nibble(0x03);  delay_us(150);
    lcd_write_nibble(0x03);  delay_us(150);
    lcd_write_nibble(0x02);  delay_us(150);   /* 4-bit mode */

    lcd_send(0x28, LCD_CMD);                  /* 4-bit, 2 lines, 5x8 font */
    lcd_send(0x0C, LCD_CMD);                  /* display on, cursor off   */
    lcd_send(0x06, LCD_CMD);                  /* cursor moves right       */
    LCD_Clear();
}

void LCD_Clear(void)
{
    lcd_send(0x01, LCD_CMD);
    delay_ms(2);                              /* clear takes 1.52 ms */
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
