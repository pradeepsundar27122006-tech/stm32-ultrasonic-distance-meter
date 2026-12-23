# Test plan and results

## 1. Reference values (343 m/s)

| True distance | Ideal Echo width | Expected display |
|---|---|---|
| 10 cm | 583 µs | 9.9 cm |
| 20 cm | 1166 µs | 19.9 cm |
| 50 cm | 2915 µs | 49.9 cm |
| 100 cm | 5831 µs | 100.0 cm |
| 200 cm | 11662 µs | 200.0 cm |
| 400 cm | 23324 µs | 400.0 cm |

Values like 9.9 instead of 10.0 come from integer truncation (`width` is whole microseconds, the division truncates). This is
listed on the roadmap. Real readings also depend on temperature (see [`theory.md`](theory.md)).

## 2. Test procedure

| # | Test | How | Pass criteria |
|---|---|---|---|
| T1 | Clock and timer | Temporary program toggles PA1 with `delay_us(1000)` high and low, measure with a scope or logic analyser | 500 Hz square wave (2 ms period). Other values mean a wrong clock or prescaler |
| T2 | LCD | Print two fixed lines | Text readable, no garbage |
| T3 | Trigger | Scope on PA1 | One pulse of about 10 µs, then idle low |
| T4 | Echo | Scope on PA0 (after the divider) | HIGH about 3.3 V, width matches the table for the object distance |
| T5 | Distance | Ruler against a flat hard wall, readings at several distances | See table below |
| T6 | No echo | Disconnect Echo or point the sensor at open space | `No echo` after about 60 ms, no hang |
| T7 | Range | Object closer than 2 cm and farther than 400 cm | `Out of range` or `No echo`, never nonsense |
| T8 | Update rate | Move a hand in front of the sensor | Display follows, about 10 updates per second |
| T9 | Stability | Fixed object for 1 minute | Readings within about ±0.5 cm |

## 3. Results (to be filled in)

Environment: ______________ (Proteus 8.13 / real Blue Pill), firmware: ______ (HAL / register-level), temperature: ____ °C

| Ruler distance (cm) | Echo width on scope (µs) | LCD reading (cm) | Error (cm) |
|---|---|---|---|
| 10 | | | |
| 20 | | | |
| 50 | | | |
| 100 | | | |
| 200 | | | |

| Test | Pass / fail | Notes |
|---|---|---|
| T1 | | |
| T2 | | |
| T3 | | |
| T4 | | |
| T6 | | |
| T7 | | |

## 4. Comparing displayed and real distance

`error = displayed - ruler`. Measure from the sensor face to a flat hard surface at a right angle. Repeat each distance
several times. If the error grows with distance by a constant factor, check the clock (72 MHz) and prescaler (71) first, then temperature.
