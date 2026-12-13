# Changelog — Koshi FloodGuard

This file supersedes no existing changelog: no `CHANGELOG.md` existed before
this 2.1 release. It is linked from `README.md` and
`V2_1_RELEASE_REPORT.md`. User instruction: "Create CHANGELOG.md List every
significant version 2.1 change."

## [2.1.0] — 2026-12-13

### Safety

- Fail-safe startup: the servo is driven to CLOSED before sensors or network;
  the barrier cannot open until a full 20 s safe-recovery gate passes.
- Added an explicit startup interlock state (`startupInterlock`) visible on the
  LCD, serial console, JSON API and dashboard.
- Barrier closure conditions are now evaluated continuously in
  `updateBarrierInterlocks()`, including WARNING + rapid rise + heavy rain
  after the warning transition has already happened.
- Critical reset is latched and can only be cleared by the **local** ACK
  button or serial `ack`; remote ACK cannot clear it or open the barrier.
- Sensor failure/degraded fusion remains conservative: the higher valid
  reading wins; neither sensor valid produces `null`, never a fake 0 %.
- Wi-Fi is started asynchronously after local safety initialization.

### Real-time behaviour

- Replaced `pulseIn()` ultrasonic acquisition with an ECHO edge ISR and a
  non-blocking state machine (up to three samples, median, 60 ms timeout).
- Moved Wi-Fi, MQTT, HTTP, MQTT event publishing and SD CSV writes into a
  FreeRTOS network task on core 0. The safety loop on core 1 uses a mutex and
  bounded queues and performs no blocking network I/O.
- Added safety-loop timing metrics: max/avg execution, max loop gap, lock wait,
  ultrasonic measure/cycle time, network connect time and attempts.
- Derived the rapid-rise window bounds from `RAPID_RISE_WINDOW_MS`.

### Security

- Strict MQTT command parser: only the exact JSON `{"cmd":"ack"}` on the exact
  command topic is accepted; empty, oversized, malformed and extra-field
  payloads are rejected.
- Remote ACK is MUTE-ONLY and cannot clear the critical latch, change a
  threshold or open the barrier.
- Physical mode supports MQTT over TLS with CA verification and broker
  credentials from a git-ignored `secrets.h`.
- Physical HTTP control requires `X-Koshi-Token`; permissive CORS is limited
  to the documented Wokwi demo. Remote control is disabled when the physical
  secure configuration is incomplete.
- Configurable per-installation MQTT topic namespace.
- Unique MAC-based MQTT client identifier.

### Data and health

- Added sensor health states: INITIALIZING, ONLINE, FAULT, STALE, SIMULATED,
  with last-good age.
- Invalid water/ultrasonic samples are `null` in JSON and empty fields with
  validity columns in CSV; charts draw gaps.
- Sensor CSV expanded to 29 columns; event CSV expanded to 12 columns, with
  schema migration of 2.0 files to `_v20.csv`.
- CSV schema marker and headers are created on the card; write failures set SD
  FAULT without stopping safety monitoring.
- Added `fault sd on|off` bench injection for storage-failure testing.

### Configuration

- Added `KOSHI_BUILD_MODE` = `KOSHI_MODE_WOKWI` or `KOSHI_MODE_PHYSICAL`.
- Wokwi keeps DHT22 on GPIO15; physical mode uses DHT11 on GPIO4 with a 10 kΩ
  pull-up documented in `docs/WIRING.md`.
- Centralized water/rain calibration constants, LDR thresholds, timings and
  security policy.
- Added `firmware/secrets.h.example`; `secrets.h` is git-ignored.

### Dashboard

- Version 2.1 labels; LIVE · WOKWI ESP32 vs LIVE · PHYSICAL ESP32 source
  labels; DISCONNECTED and LIVE STALE states with message age.
- Startup interlock, warning combination, degraded mode/trusted sensor and
  critical-reset flags.
- Nine-row sensor health (water, ultrasonic, rain, DHT, LDR, RTC, SD, Wi-Fi,
  MQTT) with simulated/stale distinction.
- Null-safe water gauge and gap-aware SVG trend paths.
- MQTT ACK now publishes `{"cmd":"ack"}` and is labelled MUTE-ONLY; the button
  is disabled when the firmware reports remote control unavailable.

### Documentation

- Added `docs/AUDIT_V2_1.md`, this changelog and `V2_1_RELEASE_REPORT.md`.
- Updated `README.md`, `docs/ARCHITECTURE.md`, `docs/WIRING.md`,
  `docs/SENSOR_CALIBRATION.md`, `docs/TESTING.md`,
  `docs/HARDWARE_IMPLEMENTATION.md`.

### Verification

- Wokwi simulation compiled and ran; startup, WARNING/DANGER/CRITICAL,
  warning-combination closure, recovery, remote-ACK restriction and local
  reset were observed in the serial console.
- Physical build mode compiled and booted in Wokwi with no credentials; it
  correctly stayed local-only. Real hardware was not tested.

## [2.0.0] — 2026-12-12

- Initial competition build: ESP32 DevKit C V4, dual water sensing, DHT22,
  LDR, RTC, microSD, LCD, servo barrier, LEDs/buzzer, ACK button, Wi-Fi,
  HTTP API, MQTT telemetry, responsive dashboard, 14 test scenarios.
- Wokwi project: https://wokwi.com/projects/483296757987164161
