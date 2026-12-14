# Changelog — Koshi FloodGuard

This file supersedes no existing changelog: no `CHANGELOG.md` existed before
this 2.1 release. It is linked from `README.md` and
`V2_1_RELEASE_REPORT.md`. User instruction: "Create CHANGELOG.md List every
significant version 2.1 change."

## [2.1.2] — 2026-12-13

Workspace cleanup, dashboard rendering performance and documentation
consolidation. **No firmware safety logic, thresholds, MQTT topics or broker
changed.**

### Repository

- One canonical workspace; removed the duplicate distribution/staging copies
  and the superseded 2.0 screenshots.
- Added `.gitattributes` (LF for sketch/web sources), a single MQTT reference
  (`docs/MQTT.md`) and sanitized `examples/` configuration guides.
- Moved `secrets.h.example` beside the sketch
  (`firmware/koshi_floodguard/`) so `#include "secrets.h"` resolves correctly
  in Arduino IDE 2.x.
- Consolidated the README and removed stale release/packaging artifacts.

### Dashboard

- Render loop reduced from 500 ms to 1 s; the event list, health grid, trend
  chart, quality flags and link-health rows are rebuilt only when their
  content signature changes.
- Hidden tabs skip repaints and paint the latest frame on return.
- MQTT reconnect now ignores late events from a superseded client, so a
  reconnect cannot overwrite the new link state.
- Live chart history capped at 60 frames (2 min at 2 s) to match the label.
- Added a data-URI favicon, theme metadata and a reduced-motion stylesheet
  preference. No visual identity or feature was removed.

### Firmware

- Removed unused symbols (`stateRank`, `severityName`/`EventSeverity`,
  `remoteAckAllowed`, `wifiStateChanges`, `sdErrorReported`, `bootMs`,
  `lastButtonCheckMs`, `wifiWasConnected`) and one duplicate declaration.
- Event payloads now report the actual build source (`WOKWI_ESP32` or
  `PHYSICAL_ESP32`) instead of a hardcoded Wokwi label.
- Added explicit `initializeWebServer()`/`printMetrics()` prototypes and
  corrected a CSV column-count comment. **No behaviour change in Wokwi mode.**

### Documentation

- README now covers purpose, architecture, Wokwi, dashboard, download, local
  run, firmware configuration, MQTT, namespaces, physical build, components
  and limitations.
- Removed personal absolute paths and stale firmware line counts/hashes.

## [2.1.1] — 2026-12-13

Live-link reliability patch. No safety logic, thresholds, topics or broker
changed.

### Root cause (reproduced)

1. **Wokwi throttles a hidden simulation.** With the Wokwi tab in the
   background, the ESP32 publishes nothing (measured: 0 telemetry frames in
   20 s; 7 frames in 15 s once the tab is foregrounded). The dashboard's
   WSS socket to EMQX stays healthy, so the page showed "connected ·
   broker.emqx.io" while waiting forever for telemetry.
2. **The first simulation start after a build can leave the station IDLE.**
   `WiFi.status()` stayed `0 (WL_IDLE_STATUS)` and `WiFi.begin()` never
   associated; the same sketch connected in ~2 s after a manual Restart.
   Nothing on the serial console said so.
3. **Duplicate MQTT client IDs.** Every simulation instance derived the same
   ID (`koshi-fg21-<chip>`), so two tabs of the project fight over one broker
   session (verified with two clients on the same ID: each connection kicks
   the other).

### Firmware

- MQTT client ID is now `koshi-fg21-<chip4>-<boot4>`; the per-boot token
  prevents two simulator windows (or a reconnect that races the broker's
  session expiry) from kicking each other. The chip prefix still identifies
  the board.
- Wi-Fi supervisor no longer re-calls `WiFi.begin()` while an association is
  in progress (that aborts it). It only retries from an idle/failed state,
  forces a station reset after three idle retries, and enables
  `WiFi.setAutoReconnect(true)`.
- Serial diagnostics added: `[WIFI] status=`, `[WIFI] begin attempt=`,
  `[WIFI] station idle - full reset #`, `[WIFI] connected ip=`,
  `[MQTT] publish topic=/interval=`, `[MQTT] publish FAILED topic=/len=/state=`
  and a 30 s `[MQTT] diag` line with client, topic, payload length, ok/fail
  counts, reconnect count and the age of the last successful publish. No
  credentials are printed.
- `metrics` now also reports `wifiAttempts`, `wifiResets`, `mqttReconnects`,
  `pubOk` and `pubFail`.

### Dashboard

- Broker link and device telemetry are shown as separate, independent rows:
  **BROKER LINK** (`CONNECTED`/`RECONNECTING`/`DISCONNECTED`/`ERROR`) and
  **ESP32 TELEMETRY** (`RECEIVING LIVE DATA`/`WAITING FOR DEVICE`/
  `LIVE STALE`/`DEVICE DISCONNECTED`), plus the last telemetry time, age,
  source, payload size and the acknowledged subscription topic.
- An actionable hint appears when the broker is connected but the device is
  silent (Wokwi tab hidden, or the simulation needs a Restart).
- `[kf-mqtt]` console trail: connect, subscribe request, subscribe
  acknowledgement, incoming topic and byte count, JSON parse result and the
  accept/reject decision.
- The badge no longer implies a live device merely because the browser
  connected to EMQX.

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
