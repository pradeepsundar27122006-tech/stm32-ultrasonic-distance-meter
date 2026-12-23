# Firmware architecture

## Modules

```mermaid
flowchart LR
    main[main.c<br/>clock, TIM2, loop, maths] --> lcd[lcd.c<br/>HD44780 4-bit driver]
    main --> regs[regs.h<br/>register-level only]
    lcd -->|delay_us| main
    subgraph Hardware
      TIM2[TIM2<br/>1 us counter + capture]
      GPIO[GPIOA / GPIOB]
    end
    main --> TIM2
    main --> GPIO
    lcd --> GPIO
```

`delay_us()` lives in the timer part and is used by the LCD driver. Its time base is the TIM2 counter, so TIM2 must be
running before `LCD_Init()`.

## Main loop

```mermaid
flowchart TD
    A[Clear echo_done, capture_state<br/>capture edge = rising] --> B[Trigger pulse 10 us on PA1]
    B --> C{echo_done within 60 ms?}
    C -- yes --> D[width = t2 - t1<br/>d10 = width x 1715 / 10000]
    D --> E{2.0 to 400.0 cm?}
    E -- yes --> F[Show 'xx.x cm']
    E -- no --> G[Show 'Out of range']
    C -- no --> H[Show 'No echo']
    F --> I[Wait 100 ms]
    G --> I
    H --> I
    I --> A
```

## Interrupt (TIM2 capture)

```mermaid
stateDiagram-v2
    [*] --> WaitRising
    WaitRising --> WaitFalling: capture: t1 = CCR1, polarity = falling
    WaitFalling --> WaitRising: capture: t2 = CCR1, polarity = rising, echo_done = 1
```

The handler only stores timestamps and sets a flag (microseconds of work). Printing to the LCD takes milliseconds and
stays in the main loop.

## Shared variables

| Variable | Written by | Read by | Note |
|---|---|---|---|
| `t1`, `t2` | interrupt | main | `volatile uint16_t` |
| `capture_state` | interrupt, main (reset) | interrupt | `volatile uint8_t` |
| `echo_done` | interrupt, main (clear) | main | `volatile uint8_t` |

## Timing budget

| Item | Value |
|---|---|
| Timer tick | 1 µs |
| Trigger pulse | 10 µs |
| Longest valid Echo | about 38 ms |
| Echo timeout | 60 ms |
| Pause between measurements | 100 ms |
| One LCD character | two nibbles x (2 µs + 50 µs), about 0.1 ms |
| Update of one 16-character row | about 1.7 ms |
| Measurement period | about 100 ms + echo time + LCD time |

## LCD driver

- 4-bit mode: each byte is sent as high nibble then low nibble, each followed by an Enable pulse.
- Start sequence from the HD44780 datasheet (0x3, 0x3, 0x3, 0x2), then `0x28`, `0x0C`, `0x06`, clear.
- HAL version writes four pins with four `HAL_GPIO_WritePin` calls. Register version puts the whole nibble on PB12 to PB15 with one `BSRR` write.
