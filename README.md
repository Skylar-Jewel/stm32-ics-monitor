# STM32 ICS Process-Integrity Monitor

An independent, passive, FreeRTOS-based security monitor for a Siemens S7-1200
tank fill-and-drain system, running on an STM32 Nucleo-F446RE.

The monitor only observes four I/O lines (high float, low float, drain valve,
pump). It never drives the PLC, pump, or valve.

## Status

- **Hardware tested:** Firmware successfully built and flashed to the STM32 Nucleo-F446RE.
- **Signal monitoring verified:** Four PLC signals are monitored through an optocoupler interface using GPIO inputs.
- **FreeRTOS architecture implemented:** Four application tasks, two queues, an event group, and an independent hardware watchdog.
- **Detection rules implemented:** Five process-integrity rules covering sensor inconsistencies, actuator interlock violations, abnormal operating durations, and actuator chatter.
- **Runtime validation completed:** Captured and analyzed three operating cycles to evaluate normal system behavior and calibrate detection thresholds.
- **Serial monitoring verified:** Runtime state transitions, system status, and event reporting are observable through a UART serial terminal.
- **Pump-duration calibration updated:** Normal pump operation of approximately four minutes is accounted for when evaluating abnormal runtime behavior.

## What it can and cannot detect

| Category | Examples |
|---|---|
| **Observed** (directly visible on the 4 lines) | Impossible sensor state, pump running while tank is full, valve open on an empty tank, rapid actuator toggling |
| **Inferred** (a symptom but cause is uncertain) | Pump or valve running far longer than normal |
| **Not detectable** | Network scanning, S7comm traffic, program downloads, PLC STOP, credential attacks, or any attack that leaves all four signals physically plausible |

Every alert is tagged `OBSERVED` or `INFERRED` so the output never claims more
than the hardware can see.

## Hardware

- STM32 Nucleo-F446RE development board
- Siemens S7-1200 PLC (1215C)
- Four-channel optocoupler interface
- UART serial monitoring at 115200 baud

The STM32 monitors the four PLC signals in parallel through optocouplers. The PLC retains exclusive control of the pump and drain valve.

See [docs/pinmap.md](docs/pinmap.md). The four lines are tapped in parallel with
the PLC I/O and read as inputs only (3.3 V logic through optocouplers).

## Architecture

Four FreeRTOS tasks, two queues, one event group, and the hardware watchdog.

| Task | Priority | Runs | Role |
|---|---|---|---|
| Supervisor | 4 | every 500 ms | Feeds the IWDG only if every other task checked in |
| Input | 3 | every 10 ms | Samples pins, debounces, posts edges to the event queue |
| Analyzer | 2 | on event, or every 100 ms | Updates process state, evaluates rules |
| Reporter | 1 | on record, or every 250 ms | The only task that touches the UART; heartbeat and alert LED |

Only the Reporter blocks on I/O, so a slow serial write can never delay input
sampling.

## Detection rules

| ID | Condition |
|---|---|---|
| R1 | High float asserted without low float |
| R2 | Pump on while high float asserted, beyond a grace window |
| R3 | Valve open while low float not asserted, beyond a grace window |
| R4 | Pump or valve on longer than a baseline limit | 
| R5 | Too many pump or valve edges within a time window | 

The rule engine (`App/Src/rules.c`) is pure C with no HAL or RTOS dependency.

## Runtime Validation

Three operating cycles were captured using the project's Python serial logger and analyzed to establish normal operating behavior.

Validation focused on:

- GPIO input states and signal transitions
- Pump and drain valve activation/deactivation
- Sensor state consistency
- Event reporting and runtime behavior
- Distinguishing normal operating durations from abnormal conditions

The pump's approximately four-minute operating duration was identified as expected behavior and incorporated into timeout calibration.

## Build

1. Install **STM32CubeMX** (standalone) and **STM32CubeIDE 2.x** from st.com.
2. In CubeIDE: File > Import > Existing Projects into Workspace, select
   `firmware/tank_monitor`, and untick "Copy projects into workspace".
3. Add `${workspace_loc:/${ProjName}/App/Inc}` to the compiler include paths.
4. Build. The build checks that the FreeRTOS configuration has a 32 KB heap,
   stack-overflow checking, and the malloc-failed hook enabled, and fails with a
   message naming the setting if not.

To change pins or peripherals, edit `tank_monitor.ioc` in CubeMX, regenerate, and
refresh the project in CubeIDE. Edit generated files only between `USER CODE`
markers.


## Serial Monitoring

Connect to the board's UART interface at 115200 baud.

Using Python's serial terminal:

```bash
py -m serial.tools.miniterm COM3 115200
```

## Repository Layout

```text
stm32-ics-monitor/
├── firmware/
│   └── tank_monitor/
│       ├── App/
│       │   ├── Inc/          # Application headers and configuration
│       │   └── Src/          # Tasks, rule engine, and application logic
│       ├── Core/
│       │   ├── Inc/          # STM32 core headers
│       │   └── Src/          # Main, GPIO, and peripheral initialization
│       ├── Drivers/          # STM32 HAL and CMSIS drivers
│       ├── Middlewares/      # FreeRTOS
│       └── tank_monitor.ioc  # STM32CubeMX project configuration
├── docs/                     # Pin mapping and design documentation
├── tools/                    # Python serial logger and capture utilities
└── README.md
```

## Third-party code

STM32 HAL and CMSIS (ST), and the FreeRTOS kernel, are included under their own
licenses.

## Planned features
- Process-aware anomaly detection (impossible sensor states, interlock
  violations, abnormal run times, actuator chatter)
- FreeRTOS architecture: 4 tasks, 2 queues, 1 event group, hardware watchdog
- Tamper-evident HMAC-chained event log with a host-side verifier
- Machine learning based anomaly detection

See [docs/pinmap.md](docs/pinmap.md) for the hardware mapping.
