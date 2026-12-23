# stm32-ultrasonic-distance-meter
STM32 ultrasonic distance meter (HAL and register-level)

A non-contact distance meter built around the STM32F103C8T6. An HC-SR04 ultrasonic sensor is triggered about ten times per second, TIM2 input capture timestamps the echo with 1 us resolution, and the distance in centimetres is shown on a 16x2 HD44780 LCD. The repository contains two independent firmware implementations (register-level C and STM32 HAL) and a draft KiCad design for a bare-chip board.

| | |
|---|---|
| Status | Prototype. HAL firmware simulated in Proteus; register-level firmware compile-checked; board draft has open review items |
| Revision | 0.1 (unreleased) |
| MCU | STM32F103C8T6, Cortex-M3, LQFP-48 (Blue Pill for the prototype) |
| Tools | Proteus 8.13, STM32CubeIDE / CubeMX, KiCad |
| CI | [![CI](https://github.com/pradeepsundar27122006-tech/stm32-ultrasonic-distance-meter/actions/workflows/ci.yml/badge.svg)](https://github.com/pradeepsundar27122006-tech/stm32-ultrasonic-distance-meter/actions/workflows/ci.yml) |

## Contents

1. [Overview](#1-overview)
2. [System architecture](#2-system-architecture)
3. [Hardware](#3-hardware)
4. [Firmware](#4-firmware)
5. [Build and run](#5-build-and-run)
6. [Simulation](#6-simulation)
7. [Verification status](#7-verification-status)
8. [Known issues and open items](#8-known-issues-and-open-items)
9. [Roadmap](#9-roadmap)
10. [Repository structure](#10-repository-structure)
11. [Documentation](#11-documentation)
12. [License](#12-license)

## 1. Overview

### Features

- HC-SR04 distance measurement, one sample about every 100 ms plus the echo time.
- Timer-based measurement: TIM2 input capture on PA0, 1 us per tick. No delay loops in the measurement path.
- Echo edges are captured in an interrupt (rising, then falling, on one channel).
- Echo time-out of 60 ms, so a missing or disconnected sensor cannot freeze the firmware.
- Range check (2 cm to 400 cm): failed readings are shown as `No echo` or `Out of range`.
- Wrap-safe 16-bit time arithmetic.
- Integer-only arithmetic: no floating point and no `printf` float support.
- 4-bit HD44780 LCD driver written from scratch for both firmware versions.
- Two firmware implementations of the same application, kept strictly separate:
  - Register-level (bare-metal) C.
  - HAL-based C for STM32CubeIDE.

### Output

```
Distance:
48.0 cm
```
<img width="711" height="597" alt="Screenshot 2026-12-21 150034" src="https://github.com/user-attachments/assets/798c0fc1-6b51-46b1-8319-4a8371b9900b" />

A failed reading shows a message on the second line (see [status messages](#status-messages)).

## 2. System architecture

```
 +-----------+  TRIG (PA1)   +-------------------+   4-bit bus    +-------------+
 |  HC-SR04  | <------------ |  STM32F103C8T6    | -------------> |  16x2 LCD   |
 |  (sensor) | ------------> |  (processing)     |  PB10 .. PB15  |  HD44780    |
 +-----------+  ECHO (PA0)   +-------------------+                |  (output)   |
   Echo through a                  TIM2: 1 us time base           +-------------+
   1k / 2k divider                 and input capture
```

### Data flow

| Step | Component | Action |
|---|---|---|
| 1 | STM32 | Sets TRIG high for 10 us, then low |
| 2 | HC-SR04 | Sends eight 40 kHz bursts and raises ECHO |
| 3 | STM32 | TIM2 captures the counter on the rising edge (t1) |
| 4 | HC-SR04 | Reflected sound returns, ECHO falls |
| 5 | STM32 | TIM2 captures the counter on the falling edge (t2) |
| 6 | STM32 | width = t2 - t1 in us; distance in tenths of a cm = width x 1715 / 10000 |
| 7 | STM32 | Formats the value with integer arithmetic and writes it to the LCD |
| 8 | STM32 | Waits 100 ms and repeats |

The formula comes from the speed of sound (343 m/s) and the fact that the sound travels to the object and back:
`distance = width x 0.0343 / 2 = width x 0.01715 cm`. See [`docs/theory.md`](docs/theory.md).

## 3. Hardware

### 3.1 Pin map

| Function | MCU pin | Mode | Notes |
|---|---|---|---|
| HC-SR04 Echo | PA0 | TIM2_CH1, input capture | Through 1k / 2k divider (5 V to about 3.3 V) |
| HC-SR04 Trigger | PA1 | Push-pull output | Idle low |
| LCD RS | PB10 | Push-pull output | 0 = command, 1 = data |
| LCD E | PB11 | Push-pull output | Enable strobe |
| LCD D4 to D7 | PB12 to PB15 | Push-pull outputs | 4-bit data |
| LCD RW | GND | - | Write-only |
| Crystal | PD0, PD1 | HSE oscillator | 8 MHz |
| Debug | PA13, PA14 | SWDIO, SWCLK | Serial Wire, kept free |

Pins deliberately avoided: PA11 and PA12 (USB), PA13 and PA14 (SWD), PA15, PB3 and PB4 (JTAG after reset), PC13 (on-board LED).

<img width="785" height="687" alt="Screenshot 2026-12-20 222603" src="https://github.com/user-attachments/assets/6b6c6cd2-f5a0-4e63-8f3d-62a7428e8bf5" />

<img width="1027" height="741" alt="Screenshot 2026-12-20 222618" src="https://github.com/user-attachments/assets/bc97ea6a-b788-4bf0-a714-9b9c76b3f82b" />


### 3.2 Bill of materials

Prototype (breadboard with Blue Pill):

| Qty | Part | Value | Notes |
|---|---|---|---|
| 1 | STM32F103C8T6 Blue Pill | - | 3.3 V logic, 8 MHz crystal on board |
| 1 | HC-SR04 | - | 5 V supply, Echo output about 5 V |
| 1 | 16x2 HD44780 LCD | - | 5 V supply, 4-bit mode |
| 1 | Potentiometer | 10 k | LCD contrast |
| 1 | Resistor | 1 k | Echo divider, upper |
| 1 | Resistor | 2 k | Echo divider, lower |
| 1 | ST-Link V2 | - | Programming and debugging |

Draft bare-chip board (from the KiCad schematic screenshot, to be verified in the project files):

| Ref | Part | Value | Notes |
|---|---|---|---|
| U1 | STM32F103CBTx | - | Schematic part is the 128 KB variant; firmware targets the C8 (pin compatible) |
| Y1 | Crystal | 8 MHz | HSE clock source |
| C5, C6 | Capacitor | 22 pF | Crystal load capacitors |
| C1 to C4 | Capacitor | 100 nF | Supply decoupling |
| R1 | Resistor | 10 k | NRST pull-up |
| SW1 | Push button | - | Reset |
| DS1 | HY1602E | 16x2 LCD | HD44780 compatible |
| J1 | 4-pin header | - | VCC, TRIG, ECHO, GND for the sensor |

### 3.3 Logic levels

The STM32F103 is a 3.3 V device. The HC-SR04 runs at 5 V and its Echo output is about 5 V.

```
ECHO --[ 1k ]--+-- PA0
               |
            [ 2k ]
               |
              GND          Vout = 5 V x 2k / (1k + 2k) = 3.33 V
```

Never connect the 5 V Echo directly to the MCU. All grounds must be common.

### 3.4 Schematic

<img width="1368" height="797" alt="Screenshot 2026-12-22 221035" src="https://github.com/user-attachments/assets/94eccaed-bb85-4369-9c23-ac9e29012b4b" />


*Figure 1. Draft schematic (KiCad). The LCD labels in this draft do not match the firmware pin map, see [section 8](#8-known-issues-and-open-items).*

### 3.5 Board

<img width="1010" height="567" alt="Screenshot 2026-12-22 221014" src="https://github.com/user-attachments/assets/8fdf322a-14ea-49c8-8e4a-77ee04e3f585" />


*Figure 2. 3D view of the draft board (KiCad). Layout statistics, design rule check and schematic parity have not been recorded for this draft.*

Details and the schematic review: [`docs/hardware.md`](docs/hardware.md).

### 3.6 Power

The prototype is powered from the Blue Pill (USB 5 V, on-board 3.3 V regulator) with the sensor and LCD on the 5 V rail. The draft bare-chip schematic has no voltage regulator, see H-2.

## 4. Firmware

### 4.1 Register-level version

Location: [`firmware/register-level`](firmware/register-level/README.md). No vendor libraries; registers are accessed directly.

| Module | Files | Responsibility |
|---|---|---|
| Register map | `inc/regs.h` | Addresses of RCC, FLASH, GPIOA/B, TIM2 and NVIC registers |
| LCD driver | `inc/lcd.h`, `src/lcd.c` | 4-bit HD44780 driver on GPIOB; one `BSRR` write sets a nibble |
| Application | `src/main.c` | 72 MHz clock, TIM2 capture, `TIM2_IRQHandler`, trigger, distance, main loop |

```
main.c --> regs.h
       --> lcd.h --> (delay_us provided by main.c)
lcd.c  --> regs.h, lcd.h
```

Design constraints:

- Clock start-up waits (HSE and PLL ready) have time-outs.
- The echo wait has a 60 ms time-out.
- Variables shared with the interrupt are `volatile`.
- The handler only stores timestamps and sets a flag; the LCD is updated in the main loop.
- The code must be built inside an *Empty* CubeIDE project (startup file and linker script come from there).

### 4.2 HAL version

Location: [`firmware/hal`](firmware/hal/README.md). Application code for a project generated by STM32CubeMX; generated files are edited only inside `USER CODE` markers.

| Module | Files | Responsibility |
|---|---|---|
| Application | `Core/Src/main.c` | CubeMX layout, capture callback, trigger, distance, main loop |
| LCD driver | `Core/Src/lcd.c`, `Core/Inc/lcd.h` | 4-bit driver on `HAL_GPIO_WritePin`; `delay_us()` on the TIM2 counter |
| Reference | `Core/Inc/main.h` | Reference copy; CubeMX regenerates this file |

The CubeMX `.ioc` file is not stored yet (see H-6).

### 4.3 Clock and timing

| Version | System clock | TIM2 clock | Prescaler | Tick |
|---|---|---|---|---|
| Register-level | 72 MHz (HSE x9 PLL) | 72 MHz (APB1 /2, timer clock doubled) | 71 | 1 us |
| HAL | 72 MHz (HSE x9 PLL) | 72 MHz (APB1 /2, timer clock doubled) | 71 | 1 us |

TIM2 is a 16-bit timer: the counter wraps every 65.536 ms. The longest valid echo is about 38 ms, so one pulse cannot wrap.

### 4.4 HC-SR04 protocol

| Phase | Timing |
|---|---|
| Trigger | High for at least 10 us |
| Burst | Eight cycles at 40 kHz, then ECHO goes high |
| Echo | High for the round-trip time |
| Range | 2 cm to 400 cm (reliable use is often below about 300 cm) |
| Cycle | At least 60 ms between measurements (firmware waits 100 ms) |

### 4.5 LCD interface

| Item | Value |
|---|---|
| Controller | HD44780 compatible |
| Bus | 4-bit, high nibble first, Enable pulse per nibble |
| Start-up | 50 ms wait, `0x3` (5 ms), `0x3`, `0x3`, `0x2`, then `0x28`, `0x0C`, `0x06`, clear |
| Cursor | Row 0 at address `0x00`, row 1 at `0x40` |
| Timing | E high 2 us, 50 us after each nibble, 2 ms after clear |

### Status messages

| Text | Meaning |
|---|---|
| `xx.x cm` | Valid reading, 2.0 to 400.0 cm |
| `No echo` | No complete echo pulse within 60 ms (nothing in range, wrong wiring, sensor not powered) |
| `Out of range` | Echo received but the result is below 2.0 cm or above 400.0 cm |

## 5. Build and run

### 5.1 HAL version (STM32CubeIDE)

1. Create a project for the STM32F103C8Tx and configure it as in [`docs/cubemx-configuration.md`](docs/cubemx-configuration.md).
2. Generate code.
3. Copy `firmware/hal/Core/Src/main.c`, `lcd.c` and `firmware/hal/Core/Inc/lcd.h` into the project.
4. Build and flash through an ST-Link (SWD), or load the `.hex` in Proteus.

### 5.2 Register-level version

1. Create an STM32F103C8Tx project with *Targeted Project Type: Empty*.
2. Copy `firmware/register-level/inc/*` and `src/*` into the project.
3. Build and flash.
4. Compile-only check without CubeIDE: `make -C firmware/register-level check`.

Do not combine the two versions in one project: both define `main()`, `delay_us()` and `LCD_Init()`.

### 5.3 Wiring check before the first run

Echo (through the divider) on PA0, Trigger on PA1, LCD RS and E on PB10 and PB11, LCD D4 to D7 on PB12 to PB15, RW and V0 as in [`docs/hardware.md`](docs/hardware.md), common ground.

## 6. Simulation

Proteus 8.13 is used for the HAL version. The Blue Pill and HC-SR04 models are third-party library parts; the LM016L is a standard Labcenter model. See [`docs/simulation.md`](docs/simulation.md).

Wokwi cannot build the HAL firmware: it compiles with the Arduino core for STM32, which already defines `HAL_TIM_IC_CaptureCallback` and `main()`.

![Wokwi wiring](docs/images/wokwi-simulation.png)

*Figure 3. Wokwi wiring with a centimetre and inch display. The sketch behind this capture is not part of this repository.*

A Proteus capture of the HAL firmware is to be added.

## 7. Verification status

| Item | Status |
|---|---|
| HAL firmware | Run in Proteus 8.13 by the author (LCD output and distance readings) |
| Register-level firmware: compile | Built with `arm-none-eabi-gcc` 13.2.1, `-Wall -Wextra -Wshadow`, no warnings; about 1.2 KB of code as objects |
| Register-level firmware: run | Not yet recorded |
| HAL firmware: compile in CI | Not covered (needs the CubeMX-generated HAL files) |
| Schematic | Review items open (section 8) |
| Board layout | Not recorded for this draft |
| Fabricated board | Not built |
| Hardware testing | Not performed; results table in [`docs/testing.md`](docs/testing.md) is empty |

## 8. Known issues and open items

| ID | Item | Impact | Action |
|---|---|---|---|
| H-1 | Schematic wires the LCD to PA10 to PA15; firmware uses PB10 to PB15 | Draft board would not match the firmware. PA11 and PA12 are USB, PA13 and PA14 are SWD | Move the LCD to PB10 to PB15 in the schematic (or change the firmware) |
| H-2 | MCU supply pins appear to be on the +5 V net and there is no regulator | STM32F103 supply is 2.0 to 3.6 V; 5 V can destroy it | Add a 3.3 V regulator and power the MCU from it; verify in the KiCad project |
| H-3 | ECHO connects to PA0 without a divider in the schematic | PA0 is an ADC pin and, to my knowledge, not 5 V tolerant (confirm in the datasheet pin table) | Add the 1k / 2k divider or a level shifter |
| H-4 | No SWD programming header in the schematic | Cannot program the chip in circuit | Add a header: 3.3 V, SWDIO (PA13), SWCLK (PA14), NRST, GND |
| H-5 | NRST pull-up goes to +5 V in the draft | Same supply issue as H-2 | Pull up to 3.3 V |
| H-6 | CubeMX `.ioc` and KiCad project files not in the repository | Configuration and design are not reproducible | Add `firmware/hal/*.ioc` and `hardware/kicad/` |
| H-7 | LCD backlight LEDA connects directly to +5 V | Current depends on the module | Check the module datasheet for a series resistor |
| F-1 | Register-level run result not recorded | Behaviour on Proteus or hardware is unconfirmed | Run and record in `docs/testing.md` |
| F-2 | Integer truncation: 50 cm can show 49.9 cm | Up to 0.1 cm low | Round to nearest (roadmap) |
| F-3 | Speed of sound fixed at 343 m/s | Error with temperature (about 1.7 % at 30 C) | Temperature compensation (roadmap) |
| S-1 | Simulation has no electrical noise or real Echo voltage | Real hardware may behave differently | Test on a physical board |

## 9. Roadmap

- [ ] Correct the schematic (H-1 to H-5, H-7) and review again.
- [ ] Add the `.ioc` file and the KiCad project to the repository.
- [ ] Run the register-level firmware and record the result.
- [ ] Test on real hardware and fill in `docs/testing.md`.
- [ ] Round to nearest instead of truncating.
- [ ] Temperature compensation and a median filter.
- [ ] Buzzer or LED distance warning.
- [ ] UART output and data logging.
- [ ] I2C LCD (PCF8574) variant.

## 10. Repository structure

```
stm32-ultrasonic-distance-meter/
├── README.md
├── CHANGELOG.md
├── CONTRIBUTING.md
├── LICENSE
├── .gitignore
├── .editorconfig
├── .github/                   CI workflow, issue template
├── docs/
│   ├── theory.md
│   ├── hardware.md
│   ├── cubemx-configuration.md
│   ├── firmware-architecture.md
│   ├── hal-vs-register.md
│   ├── simulation.md
│   ├── testing.md
│   ├── troubleshooting.md
│   ├── HAL_code_explained.pdf
│   ├── Register_level_code_explained.pdf
│   └── images/
├── firmware/
│   ├── register-level/        bare-metal C (inc, src, Makefile)
│   └── hal/                   application code for an STM32CubeIDE project
│       └── Core/{Inc,Src}
└── hardware/                  schematic and board notes
```

## 11. Documentation

| Document | Content |
|---|---|
| [`docs/theory.md`](docs/theory.md) | Ultrasound, speed of sound, timing, distance formula |
| [`docs/hardware.md`](docs/hardware.md) | Components, wiring, voltage levels, schematic review |
| [`docs/cubemx-configuration.md`](docs/cubemx-configuration.md) | Every CubeMX setting and why |
| [`docs/firmware-architecture.md`](docs/firmware-architecture.md) | Modules, flow charts, timing budget |
| [`docs/hal-vs-register.md`](docs/hal-vs-register.md) | HAL calls and their register equivalents |
| [`docs/simulation.md`](docs/simulation.md) | What works in Proteus and Wokwi |
| [`docs/testing.md`](docs/testing.md) | Test plan, expected values, results table |
| [`docs/troubleshooting.md`](docs/troubleshooting.md) | Symptoms, causes, fixes |
| [`docs/HAL_code_explained.pdf`](docs/HAL_code_explained.pdf) | HAL source with line-by-line explanation |
| [`docs/Register_level_code_explained.pdf`](docs/Register_level_code_explained.pdf) | Register-level source with line-by-line explanation |
| [`CHANGELOG.md`](CHANGELOG.md) | Version history |

## 12. License

Released under the [MIT License](LICENSE).

## Author

[@pradeepsundar27122006-tech](https://github.com/pradeepsundar27122006-tech)
