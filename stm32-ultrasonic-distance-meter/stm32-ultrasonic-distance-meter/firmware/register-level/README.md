# Register-level firmware (no HAL)

Bare-metal C that talks to the STM32F103 registers directly. Same behaviour as the HAL version.

## Files

| File | Role |
|---|---|
| `inc/regs.h` | Register addresses (RCC, FLASH, GPIOA/B, TIM2, NVIC) as readable names |
| `inc/lcd.h`, `src/lcd.c` | 4-bit HD44780 driver using GPIOB registers only (one `BSRR` write puts a nibble on D4 to D7) |
| `src/main.c` | 72 MHz clock, TIM2 input capture, `TIM2_IRQHandler`, trigger, distance, LCD output |
| `Makefile` | Compile-only check |

## Build in STM32CubeIDE

1. **File > New > STM32 Project**, part **STM32F103C8Tx**, **Targeted Project Type: Empty**. This supplies the startup file, vector table and linker script.
2. Replace the generated `main.c` and add `regs.h`, `lcd.h`, `lcd.c` under `Core/Inc` and `Core/Src`.
3. Build and flash.

Do not add these files to the HAL project: both contain `main()`, `delay_us()` and `LCD_Init()`.

## Compile check without CubeIDE

```
make check        # needs arm-none-eabi-gcc, compiles to objects only
```

Linking is not done here because the startup file and linker script belong to the CubeIDE project. The interrupt handler name
`TIM2_IRQHandler` must match the vector table of the startup file.

## Registers used

See the cheat sheet in [`../../docs/Register_level_code_explained.pdf`](../../docs/Register_level_code_explained.pdf).

## Proteus note

Register-level clock switching (HSE, PLL) and NVIC writes depend on how faithfully the Blue Pill model emulates the chip.
Confirm the behaviour in your own simulation and record it in [`../../docs/testing.md`](../../docs/testing.md).
