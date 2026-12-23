# Simulation notes

A simulation is only as good as its models. Keep these three things apart:

- a **real component** (the part you can hold),
- a **library symbol** (only a drawing in the schematic),
- an **executable model** (symbol plus behaviour, for example one that runs your firmware).

## Proteus 8.13

| Part | Used here | Notes |
|---|---|---|
| LCD `LM016L` | Labcenter HD44780 model | working LCD behaviour |
| STM32 Blue Pill | third-party community library | runs the HAL firmware in the author's setup. Behaviour for register-level clock switching and NVIC writes is not confirmed |
| `HCSR04` | third-party community library | has a settable distance box. Realism of the Echo timing and voltage level is model-dependent |

Practical steps: load `Debug/<project>.hex` into the Blue Pill model, wire exactly as in [`hardware.md`](hardware.md)
(LCD on PB10 to PB15, Echo on PA0, Trigger on PA1), run. If the LCD stays blank, first check that the LCD wires end on the **B**
pins and not on PA10 to PA15.

## Wokwi

![Wokwi](images/wokwi-simulation.png)

Wokwi compiles Blue Pill projects with the **Arduino core for STM32**. That core already contains
`HAL_TIM_IC_CaptureCallback` (in `HardwareTimer.cpp`) and its own `main()`. Building the HAL `main.c` there therefore fails with

```
multiple definition of `HAL_TIM_IC_CaptureCallback'
```

and further collisions (`main`, SysTick, clock setup) would follow. The firmware in this repository is intended for
**STM32CubeIDE** (and Proteus or real hardware).

The screenshot above shows the wiring in Wokwi with a sketch that displays centimetres and inches. That sketch is not part of this
repository. An Arduino-core port would use the `HardwareTimer` class for the input capture and `setup()`/`loop()`.
This is listed as a possible future addition and has not been written or tested.

## What a simulator cannot tell you

- Real Echo voltage and noise on the line.
- Temperature effects on the speed of sound.
- Soft or angled surfaces and sensor beam angle.

Test accuracy on real hardware, see [`testing.md`](testing.md).
