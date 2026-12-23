# STM32CubeMX configuration (HAL version)

Target: **STM32F103C8Tx**, LQFP48.

![Pinout](images/cubemx-pinout.png)

## Pinout

| Pin | Mode | User label |
|---|---|---|
| PA0 | TIM2_CH1 | |
| PA1 | GPIO_Output | `TRIG` |
| PB10 | GPIO_Output | `LCD_RS` |
| PB11 | GPIO_Output | `LCD_E` |
| PB12 to PB15 | GPIO_Output | `LCD_D4` to `LCD_D7` |
| PA13 / PA14 | SYS_JTMS-SWDIO / SYS_JTCK-SWCLK | (Debug = Serial Wire) |
| PD0 / PD1 | RCC_OSC_IN / RCC_OSC_OUT | (HSE crystal) |

GPIO outputs: level Low, mode Output Push Pull, no pull-up/pull-down, speed Low.

## System

| Setting | Value | Reason |
|---|---|---|
| SYS > Debug | Serial Wire | keeps the debug pins reserved |
| RCC > HSE | Crystal/Ceramic Resonator | accurate clock |

## Clock tree

![Clock tree](images/cubemx-clock-tree.png)

| Item | Value |
|---|---|
| HSE | 8 MHz |
| PLL source | HSE |
| PLL multiplier | x9 |
| System clock mux | PLLCLK (72 MHz) |
| AHB prescaler | /1 (HCLK 72 MHz) |
| APB1 prescaler | /2 (PCLK1 36 MHz, timer clock 72 MHz) |
| APB2 prescaler | /1 (PCLK2 72 MHz) |

The APB1 timer clock is doubled to 72 MHz because the APB1 prescaler is not 1. TIM2 sits on APB1.

## TIM2

| Setting | Value | Reason |
|---|---|---|
| Clock source | Internal Clock | |
| Channel 1 | Input Capture direct mode | listens to PA0 |
| Prescaler | 71 | 72 MHz / 72 = 1 MHz, 1 tick = 1 µs |
| Counter mode | Up | |
| Counter period (ARR) | 65535 | full 16-bit range |
| Internal clock division | No division | |
| Auto-reload preload | Disable | |
| IC polarity | Rising edge | start edge |
| IC selection | Direct TI | |
| IC prescaler | No division | capture every edge |
| IC filter | 0 | no filter, no edge delay |
| NVIC | TIM2 global interrupt enabled | needed for the capture callback |

## After Generate Code, verify in `main.c`

```c
RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2)
htim2.Init.Prescaler = 71;
```

If the generated code still shows `RCC_OSCILLATORTYPE_HSI` and `Prescaler = 0`, the `.ioc` changes were not applied or code was
not regenerated. Press **Project > Generate Code**.

Note: macros like `LCD_E_Pin` appear in `main.h` only after code generation. `lcd.h` carries guarded fallbacks.
