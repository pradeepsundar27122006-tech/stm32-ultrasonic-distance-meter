# STM32 Ultrasonic Distance Meter

![MCU](https://img.shields.io/badge/MCU-STM32F103C8T6-03234B?logo=stmicroelectronics&logoColor=white)
![Sensor](https://img.shields.io/badge/Sensor-HC--SR04-blue)
![Language](https://img.shields.io/badge/Language-C-00599C?logo=c&logoColor=white)
![Firmware](https://img.shields.io/badge/Firmware-HAL%20%7C%20Bare--metal-green)
![License](https://img.shields.io/badge/License-MIT-yellow.svg)
[![CI](https://github.com/YOUR-USERNAME/stm32-ultrasonic-distance-meter/actions/workflows/ci.yml/badge.svg)](https://github.com/YOUR-USERNAME/stm32-ultrasonic-distance-meter/actions/workflows/ci.yml)

A non-contact distance meter built on the **STM32F103C8T6 (Blue Pill)**. An **HC-SR04** ultrasonic sensor
measures the distance to an object, **TIM2 input capture** timestamps the echo with 1 µs resolution, and the
result is shown in centimetres on a **16x2 HD44780 LCD**.

The same project is implemented **twice**, so you can compare both approaches on identical hardware:

| Variant | Folder | Style |
|---|---|---|
| **HAL** | [`firmware/hal`](firmware/hal) | STM32CubeMX-generated setup + STM32 HAL drivers |
| **Register level** | [`firmware/register-level`](firmware/register-level) | Bare-metal C, direct register access, no HAL |

```
Distance:
48.0 cm
```

## Contents

- [Features](#features)
- [How it works](#how-it-works)
- [Hardware](#hardware)
- [Getting started](#getting-started)
- [Verification status](#verification-status)
- [Known issues and hardware review](#known-issues-and-hardware-review)
- [Documentation](#documentation)
- [Repository structure](#repository-structure)
- [Roadmap](#roadmap)
- [License](#license)

## Features

- Timer-based measurement: **TIM2 input capture** on PA0, 1 µs per tick (72 MHz clock, prescaler 71). No blocking delay loops in the measurement path.
- Interrupt-driven edge capture with a single channel and edge-polarity switching (rising, then falling).
- **Timeout handling**: waits at most 60 ms for an echo, so a missing sensor can never hang the firmware.
- **Range checking**: shows `No echo` and `Out of range` instead of garbage values.
- Wrap-safe 16-bit time arithmetic.
- Integer-only maths (no floating point, no `printf` float support needed).
- 4-bit HD44780 LCD driver written from scratch (HAL version and register version).
- Both firmware variants documented line by line (PDFs in [`docs`](docs)).

## How it works

```mermaid
sequenceDiagram
    participant MCU as STM32 (TIM2 + GPIO)
    participant S as HC-SR04
    participant O as Object
    MCU->>S: TRIG high for 10 us (PA1)
    S->>O: 8 x 40 kHz ultrasonic burst
    S-->>MCU: ECHO goes high (PA0, capture t1)
    O-->>S: reflected sound
    S-->>MCU: ECHO goes low (PA0, capture t2)
    Note over MCU: width = t2 - t1 (us)<br/>distance = width x 0.01715 cm
    MCU->>MCU: update LCD, wait 100 ms, repeat
```

Sound travels about 343 m/s (0.0343 cm/µs) at room temperature. The echo covers the distance twice, so:

```
distance [cm] = width [us] x 0.0343 / 2 = width [us] x 0.01715
```

The firmware computes tenths of a centimetre with integers: `d10 = width * 1715 / 10000`.
More background in [`docs/theory.md`](docs/theory.md).

## Hardware

| Part | Notes |
|---|---|
| STM32F103C8T6 "Blue Pill" | ARM Cortex-M3, 72 MHz, 8 MHz crystal |
| HC-SR04 ultrasonic sensor | 5 V supply, Echo output about 5 V |
| 16x2 character LCD (HD44780 compatible) | 4-bit mode, RW tied to GND |
| 10 kΩ potentiometer | LCD contrast (VEE/V0) |
| 1 kΩ + 2 kΩ resistors | Voltage divider on the Echo line (5 V to about 3.3 V) |
| ST-Link V2 | Flashing and debugging |

### Pin map (firmware)

| Signal | STM32 pin | Function |
|---|---|---|
| HC-SR04 Echo (via divider) | **PA0** | TIM2_CH1 input capture |
| HC-SR04 Trigger | **PA1** | GPIO output |
| LCD RS | **PB10** | GPIO output |
| LCD E | **PB11** | GPIO output |
| LCD D4 to D7 | **PB12 to PB15** | GPIO outputs |
| LCD RW | GND | write-only |
| Debug | PA13 / PA14 | SWD (kept free) |

> **Never connect the 5 V Echo signal directly to the STM32.** Use the divider
> `ECHO -> 1k -> PA0 -> 2k -> GND` (about 3.33 V). Details in [`docs/hardware.md`](docs/hardware.md).

## Getting started

### HAL version (STM32CubeIDE)

1. Create an STM32F103C8Tx project in STM32CubeIDE and configure it as described in
   [`docs/cubemx-configuration.md`](docs/cubemx-configuration.md) (HSE + PLL x9, TIM2 prescaler 71, input capture on PA0, TIM2 interrupt, labelled GPIO pins).
2. Copy `firmware/hal/Core/Src/main.c`, `lcd.c` and `firmware/hal/Core/Inc/lcd.h` into the project (keep the generated HAL files and `main.h`/`stm32f1xx_it.c`/`stm32f1xx_hal_msp.c` from CubeMX).
3. Build and flash. Full guide: [`firmware/hal/README.md`](firmware/hal/README.md).

### Register-level version (no HAL)

1. Create an **Empty** STM32F103C8Tx project in STM32CubeIDE (this provides the startup file and linker script).
2. Copy `firmware/register-level/inc/*` and `src/*` into it.
3. Build and flash. Full guide: [`firmware/register-level/README.md`](firmware/register-level/README.md).

A compile-only check runs in CI and locally with `make -C firmware/register-level check`.

## Verification status

| Item | Status |
|---|---|
| HAL firmware in Proteus 8.13 | Run by the author (LCD output and distance readings) |
| Register-level firmware: compile | Builds with `arm-none-eabi-gcc` 13.2.1, `-Wall -Wextra -Wshadow`, no warnings (about 1.2 KB of code as object files) |
| Register-level firmware: run | To be confirmed and recorded in [`docs/testing.md`](docs/testing.md) |
| Real hardware accuracy test | To be recorded in [`docs/testing.md`](docs/testing.md) |
| HAL firmware compile in CI | Not in CI (needs the CubeMX-generated HAL files, which are not stored here) |

## Known issues and hardware review

The KiCad schematic screenshots in [`docs/images`](docs/images) do **not** match the firmware pin map, and a few items need
a review before a PCB is manufactured. Summary (details and reasoning in [`docs/hardware.md`](docs/hardware.md#schematic-review)):

1. **LCD pins differ.** The schematic wires the LCD to PA10 to PA15, the firmware uses PB10 to PB15. PA11/PA12 are USB, PA13/PA14 are SWD and PA15 is JTDI, so the schematic mapping would also interfere with programming.
2. **Supply voltage.** As far as the screenshot shows, the STM32 VDD/VDDA pins sit on the +5 V net. The STM32F103 needs 3.3 V, so a regulator is required.
3. **Echo level.** The schematic connects Echo to PA0 without a divider.
4. The schematic part is STM32F103**CB**Tx (128 KB flash), the firmware targets the **C8** (64 KB). The two are pin compatible.

The review is based on screenshots only. The KiCad project files are not in this repository yet.

## Documentation

| Document | Content |
|---|---|
| [`docs/theory.md`](docs/theory.md) | Ultrasound, speed of sound, timing and the distance formula |
| [`docs/hardware.md`](docs/hardware.md) | Components, wiring, voltage levels, schematic review |
| [`docs/cubemx-configuration.md`](docs/cubemx-configuration.md) | Every CubeMX setting and why |
| [`docs/firmware-architecture.md`](docs/firmware-architecture.md) | Modules, flow charts, timing budget |
| [`docs/hal-vs-register.md`](docs/hal-vs-register.md) | HAL calls and their register equivalents |
| [`docs/simulation.md`](docs/simulation.md) | What works in Proteus and Wokwi, and what does not |
| [`docs/testing.md`](docs/testing.md) | Test plan, expected values, results table |
| [`docs/troubleshooting.md`](docs/troubleshooting.md) | Symptoms, causes, fixes |
| [`docs/HAL_code_explained.pdf`](docs/HAL_code_explained.pdf) | HAL code with line-by-line explanation |
| [`docs/Register_level_code_explained.pdf`](docs/Register_level_code_explained.pdf) | Register-level code with line-by-line explanation |

## Repository structure

```
stm32-ultrasonic-distance-meter/
├── README.md
├── LICENSE
├── CHANGELOG.md
├── CONTRIBUTING.md
├── .github/                  CI workflow, issue template
├── firmware/
│   ├── hal/                  CubeMX + HAL version
│   │   └── Core/{Inc,Src}
│   └── register-level/       bare-metal version
│       ├── inc/  src/  Makefile
├── hardware/                 schematic / PCB notes and files
└── docs/                     theory, guides, PDFs, images
```

## Roadmap

- [ ] Round to nearest instead of truncating (50 cm currently can show 49.9 cm).
- [ ] Temperature compensation of the speed of sound.
- [ ] Median filter over several readings.
- [ ] Optional display in inches.
- [ ] Buzzer or LED distance warning.
- [ ] UART output and data logging.
- [ ] I2C LCD (PCF8574) variant.
- [ ] Corrected KiCad schematic and PCB.

## License

Released under the [MIT License](LICENSE).
