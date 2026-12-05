# STM32 ICS Process-Integrity Monitor

An independent, passive, FreeRTOS-based security monitor for a Siemens S7-1200
tank fill-and-drain system, running on an STM32 Nucleo-F446RE.

The monitor only observes four I/O lines (high float, low float, drain valve,
pump). It never drives the PLC, pump, or valve.

**Status:** in development. Hardware bring-up in progress.

## Planned features
- Process-aware anomaly detection (impossible sensor states, interlock
  violations, abnormal run times, actuator chatter)
- FreeRTOS architecture: 4 tasks, 2 queues, 1 event group, hardware watchdog
- Tamper-evident HMAC-chained event log with a host-side verifier

See [docs/pinmap.md](docs/pinmap.md) for the hardware mapping.