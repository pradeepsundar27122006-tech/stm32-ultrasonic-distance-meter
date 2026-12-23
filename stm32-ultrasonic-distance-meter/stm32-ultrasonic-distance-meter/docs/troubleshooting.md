# Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| LCD completely blank | Firmware not loaded. LCD wired to the wrong pins. Contrast wrong. Timer not running | Load the HEX. LCD RS/E/D4 to D7 must be on **PB10 to PB15**. Adjust the pot or tie V0 to GND. `HAL_TIM_IC_Start_IT` (or `TIM2_CR1.CEN`) must run **before** `LCD_Init()` |
| Row of dark blocks | LCD powered but not initialised | Check start-up sequence and timing. Check the clock and prescaler: with the 8 MHz HSI clock and prescaler 0 a tick is 0.125 µs, so `delay_us()` is far too short for the LCD |
| Garbage characters | D4 to D7 swapped or D0 to D3 used | Wire D4 to D7 only, in order |
| Always `No echo` | Echo not on PA0. TIM2 interrupt off. No sensor power. Trigger missing | Echo (through divider) on PA0, Trigger on PA1. Tick *TIM2 global interrupt* in CubeMX. 5 V and GND on the sensor. Scope PA1 |
| Distance always 0 | `t2 == t1`, capture not running or wrong edge handling | Check `CC1E`, polarity switching, `CCER` and the callback or handler |
| Distance wrong by a constant factor | Wrong clock or prescaler | `Prescaler = 71`, HCLK 72 MHz, APB1 timer clock 72 MHz |
| Distance about 1.4 % low | Prescaler 72 instead of 71 | Use 71 |
| Unrealistic jumps | Echo noise, soft target, fast moves | Better target, shorter wires, divider close to PA0, add a median filter later |
| `Out of range` | Object closer than 2 cm or farther than 400 cm | Move the object |
| Hangs at start | `delay_us()` waits for a counter that never moves | Start TIM2 first, enable TIM2 clock (`RCC_APB1ENR` bit 0 in the register version) |
| Interrupt fires forever | Capture flag never cleared | Read `CCR1` (clears `CC1IF`) |
| Handler never runs | Name mismatch or NVIC not enabled | `TIM2_IRQHandler` spelling, `NVIC_ISER0` bit 28 or CubeMX interrupt checkbox |
| Build: `LCD_E_GPIO_Port undeclared` | CubeMX labels not generated | Generate code after naming pins, or use the guarded macros in `lcd.h` |
| Build: `tim.h: No such file` | Per-peripheral files not generated | Use `extern TIM_HandleTypeDef htim2;` as `lcd.c` does |
| Wokwi: `multiple definition of HAL_TIM_IC_CaptureCallback` | Wokwi uses the Arduino core | Use CubeIDE, Proteus or real hardware, see [`simulation.md`](simulation.md) |
| Proteus does not run | HEX not loaded in the Blue Pill model, or model needs power pins | Load `Debug/*.hex` in the component properties, wire the power pins the model needs |
| Cannot flash or debug | SWD pins reused or debug disabled | Keep PA13/PA14 free, set Debug = Serial Wire. If locked out, use BOOT0 and a reset |

## Useful checks

1. Scope or logic probe on PA1: a short pulse every ~100 ms.
2. Scope on PA0: pulse width matches the distance, about 58.3 µs of Echo width per cm of distance.
3. Debugger Live Expressions: `t1`, `t2`, `echo_done`, `capture_state`.
4. After code generation, check the five clock and prescaler lines listed in [`cubemx-configuration.md`](cubemx-configuration.md).
