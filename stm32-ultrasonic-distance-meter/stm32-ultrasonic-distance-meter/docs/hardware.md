# Hardware

## Bill of materials

| Qty | Part | Notes |
|---|---|---|
| 1 | STM32F103C8T6 Blue Pill | 3.3 V logic, 8 MHz crystal on board |
| 1 | HC-SR04 | 5 V supply |
| 1 | 16x2 HD44780 LCD | 5 V supply, 4-bit mode |
| 1 | 10 kΩ potentiometer | LCD contrast |
| 1 | 1 kΩ resistor | Echo divider, upper |
| 1 | 2 kΩ resistor | Echo divider, lower |
| 1 | ST-Link V2 | programming and debugging |
| - | Breadboard, wires | common ground is essential |

## Pin map (firmware, authoritative)

| Signal | Pin | Blue Pill label | Notes |
|---|---|---|---|
| Echo (after divider) | PA0 | A0 | TIM2_CH1 |
| Trigger | PA1 | A1 | push-pull output |
| LCD RS | PB10 | B10 | |
| LCD E | PB11 | B11 | |
| LCD D4 | PB12 | B12 | |
| LCD D5 | PB13 | B13 | |
| LCD D6 | PB14 | B14 | |
| LCD D7 | PB15 | B15 | |
| LCD RW | GND | | write-only |
| LCD D0 to D3 | - | | not connected |
| LCD VEE/V0 | wiper | | pot between +5 V and GND |
| LCD VSS | GND | | |
| LCD VDD | +5 V | | |
| LCD A / K | +5 V / GND | | backlight, check for a series resistor on your module |
| HC-SR04 VCC / GND | +5 V / GND | | |

Pins deliberately avoided: PA13/PA14 (SWD), PA11/PA12 (USB), PA15/PB3/PB4 (JTAG after reset), PC13 (on-board LED).

## Logic levels and the Echo divider

The STM32F103 is a 3.3 V device. The HC-SR04 is powered from 5 V and its Echo output is about 5 V.

```
ECHO ──[ R1 = 1k ]──┬── PA0
                    │
                 [ R2 = 2k ]
                    │
                   GND

Vout = 5 V x 2k / (1k + 2k) = 3.33 V
```

3.33 V is above the logic-high threshold of the STM32 and within its 3.3 V supply. The Trigger input of the HC-SR04
accepts the STM32 3.3 V output level in typical modules, check your module.

Do not connect Echo straight to the pin. PA0 is an ADC-capable pin and, to my knowledge, is **not** 5 V tolerant on the F103.
Verify in the datasheet pin table (column "I/O level"). Dividing the signal is correct for any pin.

All grounds (Blue Pill, sensor, LCD, supply) must be connected.

## Schematic review

The KiCad draft is shown in [`images/kicad-schematic.png`](images/kicad-schematic.png) and
[`images/kicad-3d-view.png`](images/kicad-3d-view.png). This review is based on those two screenshots only, the KiCad
project files are not part of the repository, so read each item as "to verify in the project".

![KiCad schematic](images/kicad-schematic.png)

| # | Observation | Why it matters | Suggested action |
|---|---|---|---|
| 1 | LCD RS, E, D4 to D7 are on **PA10 to PA15** | Firmware uses PB10 to PB15. PA11/PA12 are USB, PA13/PA14 are SWD, PA15 is JTDI, so this mapping also blocks ST-Link debugging | Move the LCD labels to PB10 to PB15, or change the firmware pin macros and CubeMX pins |
| 2 | VBAT/VDD/VDDA pins appear to be on the **+5 V** net | STM32F103 supply is 2.0 to 3.6 V. 5 V can destroy it | Add a 3.3 V regulator (for example an LDO with input and output capacitors) and power the MCU from 3.3 V |
| 3 | ECHO from header J1 goes to PA0 with no divider | 5 V into a non-5 V-tolerant pin | Add the 1k/2k divider or a level shifter |
| 4 | NRST pull-up resistor goes to +5 V | Same supply issue as 2 | Pull up to 3.3 V |
| 5 | No SWD programming header visible | Needed to flash and debug, and PA13/PA14 are used by the LCD in the draft | Add a 4-pin SWD header (3V3, SWDIO, SWCLK, GND) |
| 6 | Part is STM32F103**CB**Tx (128 KB flash) | Firmware targets the C8 (64 KB) | Pin compatible. Choose the part you actually buy and keep CubeMX in sync |
| 7 | LCD LEDA goes directly to +5 V | Backlight current depends on the module | Check the module datasheet for a series resistor |

Positive points visible in the draft: 8 MHz crystal with 22 pF capacitors, four 100 nF decoupling capacitors, BOOT0 to GND,
NRST push button with pull-up, LCD RW to GND and V0 to GND, Echo and Trigger on PA0 and PA1.

![3D view](images/kicad-3d-view.png)

## Wokwi wiring

[`images/wokwi-simulation.png`](images/wokwi-simulation.png) shows a Wokwi simulation of the sensor and LCD on a Blue Pill.
It displays a centimetre and an inch line. That sketch is not part of this repository, see [`simulation.md`](simulation.md).
