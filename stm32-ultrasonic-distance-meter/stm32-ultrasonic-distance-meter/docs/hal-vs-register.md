# HAL versus register-level programming

Both versions drive the same hardware. The chip cannot tell which one wrote a register.

| HAL call | Register operation | What happens |
|---|---|---|
| `__HAL_RCC_GPIOB_CLK_ENABLE()` | `RCC_APB2ENR \|= (1u << 3)` | clock to GPIOB on |
| `HAL_GPIO_Init(GPIOB, ...)` | `GPIOB_CRH` fields (`0x22222200` for PB10 to PB15) | pins become output push-pull 2 MHz |
| `HAL_GPIO_WritePin(p, pin, SET)` | `GPIOx_BSRR = pin` | atomic set |
| `HAL_GPIO_WritePin(p, pin, RESET)` | `GPIOx_BSRR = pin << 16` | atomic reset |
| `HAL_RCC_OscConfig()` | `RCC_CR` (HSEON, HSERDY, PLLON, PLLRDY), `RCC_CFGR` (PLLSRC, PLLMUL) | crystal and PLL start |
| `HAL_RCC_ClockConfig(..., FLASH_LATENCY_2)` | `FLASH_ACR`, `RCC_CFGR` (SW, PPRE1) | wait states, bus dividers, switch to PLL |
| `HAL_TIM_IC_Init()` | `RCC_APB1ENR` bit 0, `TIM2_PSC`, `TIM2_ARR`, `TIM2_EGR` UG | timer clock, 1 µs tick |
| `HAL_TIM_IC_ConfigChannel()` | `TIM2_CCMR1` (CC1S), `TIM2_CCER` (CC1P) | channel 1 is an input on PA0 |
| `HAL_TIM_IC_Start_IT()` | `TIM2_CCER` CC1E, `TIM2_DIER` CC1IE, `TIM2_CR1` CEN | capture, interrupt and counter on |
| `HAL_NVIC_EnableIRQ(TIM2_IRQn)` | `NVIC_ISER0 \|= (1u << 28)` | interrupt enabled in the core |
| `HAL_TIM_ReadCapturedValue()` | read `TIM2_CCR1` | timestamp (also clears CC1IF) |
| `__HAL_TIM_SET_CAPTUREPOLARITY()` | `TIM2_CCER` bit 1 (CC1P) | edge selection |
| `HAL_TIM_IC_CaptureCallback()` | body of `TIM2_IRQHandler` | HAL dispatches from its own handler |
| `HAL_Delay()`, `HAL_GetTick()` | SysTick 1 ms counter | replaced by TIM2-based delays in the register version |

| | HAL | Register level |
|---|---|---|
| Strengths | readable, quick, CubeMX setup, portable across STM32 families, argument checks | smallest code, predictable timing, full control, shows what the hardware does |
| Weaknesses | larger code, call overhead, hides the hardware | slow to write, easy to pick a wrong bit, not portable (this GPIO code is F1 only) |
| Typical use | prototypes, complex peripherals (USB, Ethernet) | tight timing, small devices, learning |

Third option: **LL drivers**, thin and readable wrappers close to the registers.

## What differs in this project

| Item | HAL | Register |
|---|---|---|
| Pin names | CubeMX labels (`LCD_E_Pin`) | bit masks in `lcd.c` |
| LCD nibble | 4 `HAL_GPIO_WritePin` calls | 1 `BSRR` write |
| Text | `snprintf` | hand-written `put_uint` |
| Timeout clock | SysTick (`HAL_GetTick`) | TIM2 counter, 1 ms slices |
| Interrupt | HAL dispatcher + callback | own `TIM2_IRQHandler` |

Do not mix HAL and direct register writes on the same peripheral without care: HAL keeps its own state in the handle.
