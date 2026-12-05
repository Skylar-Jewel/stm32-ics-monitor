# Hardware pin map

| Signal      | Nucleo pin | MCU pin | Wire   | Active level | Asserted means         |
|-------------|------------|---------|--------|--------------|------------------------|
| High float  | D2         | PA10    | Blue   | HIGH         | Water at/above high mark |
| Low float   | D3         | PB3     | Yellow | LOW          | Water at/above low mark  |
| Drain valve | D4         | PB5     | Orange | LOW          | Valve open               |
| Pump        | D5         | PB4     | Green  | LOW          | Pump on                  |

All four lines are taps in parallel with the PLC I/O, read as inputs only.
The STM32 never drives these lines.

## Electrical notes
- Optocoupler output side powered at 3.3 V (logic-level safe for the STM32).
- One channel measured: 7.2 mV (low) and 2.69 V (high).
- TODO: measure the remaining three channels in both states.
- Nucleo and optocoupler output side must share ground.
- PB3 and PB4 reset to JTAG functions -> firmware must not trust them
  until GPIO is configured and settled.

## Open items
- Whether any line needs an internal pull-up/pull-down
- PLC reaction time between a float change and pump/valve change
- Typical durations of fill and drain cycles