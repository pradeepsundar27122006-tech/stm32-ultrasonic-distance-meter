# Theory

## Ultrasonic ranging

Sound above 20 kHz is called ultrasound. The HC-SR04 transmits 8 bursts at 40 kHz and listens for the reflection.
The module generates the burst itself. The microcontroller only starts a measurement and times the answer.

## Trigger and Echo

| Signal | Direction | Meaning |
|---|---|---|
| TRIG | MCU to sensor | A HIGH pulse of at least 10 µs starts one measurement |
| ECHO | sensor to MCU | HIGH for as long as the sound needed for the round trip |

```
TRIG   ____|‾‾‾‾|______________________________
            10us
burst       ____ |||||||| (8 x 40 kHz) ________
ECHO   _____________________|‾‾‾‾‾‾‾‾‾‾‾|______
                             <-- width -->
```

The distance is **not** in the Trigger pulse. It is in the **width of the Echo pulse**.

## Speed of sound

Approximately `v = 331.3 + 0.606 x T` m/s with `T` in °C. At 20 °C this is 343.4 m/s, used here as 343 m/s.

| Temperature | v (m/s) | Error if 343 m/s is assumed |
|---|---|---|
| 0 °C | 331 | about +3.6 % too large |
| 20 °C | 343 | about 0 % |
| 30 °C | 349 | about -1.7 % too small |

## Distance formula

The sound travels to the object and back, so the measured time covers the distance twice.

```
distance = speed x time / 2
         = 0.0343 cm/us x width / 2
         = width x 0.01715 cm            (width in microseconds)
```

Integer implementation (tenths of a centimetre):

```
d10 = width * 1715 / 10000
```

`width` is at most 65535, so `width * 1715` is at most about 112 million and fits in 32 bits.
Integer division truncates, so a result that is mathematically 49.99 cm is shown as 49.9 cm.

## Timer measurement

TIM2 runs at 1 MHz (72 MHz / (71 + 1)), so one tick is 1 µs. Input capture copies the counter into `CCR1` in hardware at the
moment of the edge, with no software delay.

```
1. capture on RISING edge   -> t1 = CCR1, switch to FALLING
2. capture on FALLING edge  -> t2 = CCR1, switch back to RISING
3. width = (uint16_t)(t2 - t1)
```

The 16-bit subtraction stays correct when the counter wraps from 65535 to 0 between the two captures, as long as the pulse is
shorter than 65.536 ms. The longest valid Echo of the sensor is about 38 ms.

## Limits of the method

- Datasheet range 2 cm to 400 cm. Reliable use is often better below about 300 cm.
- Soft surfaces (cloth, foam) absorb sound. Angled surfaces reflect it away.
- Wait more than 60 ms between measurements so old echoes die out. The firmware waits 100 ms.
- Temperature changes the speed of sound (table above).
