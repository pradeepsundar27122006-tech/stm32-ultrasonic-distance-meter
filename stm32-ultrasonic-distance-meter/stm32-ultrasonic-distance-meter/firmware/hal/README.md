# HAL firmware

STM32Cube HAL implementation. CubeMX generates the clock, GPIO and TIM2 setup, the files here add the application.

## Files

| File | Role |
|---|---|
| `Core/Src/main.c` | Complete `main.c` (CubeMX layout, user code between the `USER CODE` markers) |
| `Core/Src/lcd.c` | HD44780 4-bit LCD driver using HAL GPIO, `delay_us()` based on the TIM2 counter |
| `Core/Inc/lcd.h` | LCD API and pin macros (guarded, safe with or without CubeMX labels) |
| `Core/Inc/main.h` | Reference copy. CubeMX regenerates this file, normally do not replace yours |

The CubeMX project file (`*.ioc`) and the HAL drivers are not stored here. Add your own `.ioc` to this folder if you want the
configuration versioned (it is the source of truth for the generated code).

## Build steps

1. STM32CubeIDE: **File > New > STM32 Project**, part **STM32F103C8Tx**, language C.
2. Configure the peripherals exactly as in [`../../docs/cubemx-configuration.md`](../../docs/cubemx-configuration.md).
3. **Project > Generate Code**.
4. Copy `main.c`, `lcd.c` into `Core/Src` and `lcd.h` into `Core/Inc`.
5. Build (hammer icon). Optionally enable *Convert to Intel Hex* under *MCU Post build outputs*.
6. Flash with ST-Link or load the `.hex` in Proteus.

## Checks after generating code

`main.c` must contain: `RCC_OSCILLATORTYPE_HSE`, `RCC_PLL_MUL9`, `FLASH_LATENCY_2`, `htim2.Init.Prescaler = 71`.
`stm32f1xx_it.c` must contain `TIM2_IRQHandler`. If the LCD stays blank, see [troubleshooting](../../docs/troubleshooting.md).

## Platform note

This project is a CubeIDE/HAL build. It does not compile in Wokwi, which builds with the Arduino core for STM32 and defines its own
`HAL_TIM_IC_CaptureCallback` and `main()` (see [`docs/simulation.md`](../../docs/simulation.md)).
