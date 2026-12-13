# Koshi FloodGuard 2.1 — Release Report

**Project:** Koshi FloodGuard 2.1
**Version:** 2.1.0
**Release date:** 2026-12-13
**Wokwi project:** https://wokwi.com/projects/483296757987164161
**Local folder:** `C:\Users\KRISH\koshi-floodguard-2`
**Baseline backup:** `C:\Users\KRISH\koshi-floodguard-2-backup-v2.0`

This report supersedes no existing report; no release report existed for 2.0.
It is linked from `README.md` and `CHANGELOG.md`. User instruction: "Create
V2_1_RELEASE_REPORT.md Include: Completed fixes. Remaining bugs. Compile
results. Wokwi results. Dashboard results. Test results. Known limitations.
Hardware preparation."

---

## A. Project information

| Item | Value |
|---|---|
| Name | Koshi FloodGuard 2.1 |
| Firmware | `firmware/koshi_floodguard.ino` — 3,292 lines |
| Wokwi title | Koshi FloodGuard 2.1 (project ID preserved) |
| Board | ESP32 DevKit C V4 |
| Build modes | `KOSHI_MODE_WOKWI` (verified), `KOSHI_MODE_PHYSICAL` (compile/boot verified) |
| Dashboard | `dashboard/index.html` + LIVE MQTT / DEMO twin |
| Documentation | README, ARCHITECTURE, WIRING, SENSOR_CALIBRATION, TESTING, HARDWARE_IMPLEMENTATION, AUDIT_V2_1, CHANGELOG |

## B. Completed fixes

| 2.0 issue | 2.1 resolution | Verified |
|---|---|---|
| Barrier opened at boot before sensors | Servo written to CLOSED in `initializePins()`; `startupInterlock` holds it closed; only the 20 s recovery gate can open it | Wokwi: boot at 20 %, 83 %, 92 % |
| Blocking Wi-Fi at startup | `initializeNetwork()` starts Wi-Fi asynchronously; network task is created last | Wokwi: local sensor init completes before Wi-Fi |
| WARNING + rapid rise + heavy rain only checked on transition | `updateBarrierInterlocks()` evaluates every safety cycle | Wokwi: barrier closed at WARNING when rain changed to 90 % |
| `pulseIn()` ultrasonic blocking | ECHO edge ISR + asynchronous trigger/cooldown state machine; 3 attempts, 60 ms deadline, median | Wokwi: valid 81 cm; metrics max measure 20.9 ms |
| Network in the safety loop | FreeRTOS network task (core 0): Wi-Fi, MQTT, HTTP, MQTT events, SD writes; mutex + bounded queues | Wokwi: network connect 812 ms did not affect safety; lock wait 5.4 ms |
| MQTT substring ACK/reset | Strict exact `{"cmd":"ack"}` parser, exact topic, ≤96 bytes | Wokwi: `ack`, `{"cmd":"reset"}`, extra-field JSON rejected; exact JSON queued |
| Remote ACK could clear critical latch | Remote ACK is mute-only; local button/serial `ack` is the only critical-reset authority | Wokwi: remote ACK during CRITICAL left `criticalReset=true` |
| Invalid ultrasonic became 0 | `null` in JSON, empty CSV fields + validity columns, chart gaps | Wokwi: SENSOR_FAILURE row had empty fields |
| Hardcoded rapid-rise 25–35 s | Derived from `RAPID_RISE_WINDOW_MS ± 5000` | Code review |
| Sensor health only ONLINE/FAULT | INITIALIZING / ONLINE / FAULT / STALE / SIMULATED + last-good age | Dashboard health grid |
| Unauthenticated ACK, CORS `*` | Physical mode requires `X-Koshi-Token`, same-origin; demo documented open; remote control disabled without TLS config | Physical compile/boot (local-only) |
| CSVs lacked validity/degraded fields | 29-column sensor CSV, 12-column event CSV, schema migration | Serial `[DATA]` rows |
| No build modes | `KOSHI_MODE_WOKWI` / `KOSHI_MODE_PHYSICAL`, DHT22/DHT11, calibration constants | Both modes compiled |
| No diagnostics | `metrics` + JSON timing fields | `[METRICS]` measured |

## C. Compilation

| Configuration | Result | Evidence |
|---|---|---|
| Wokwi simulation (`KOSHI_MODE_WOKWI`) | **PASS** | Wokwi compiled and ran; serial banner `KOSHI FLOODGUARD 2.1`; RTC/SD/Wi-Fi/MQTT online |
| Physical (`KOSHI_MODE_PHYSICAL`) | **PASS (compile/boot)** | Wokwi compiled and booted with `[WIFI] no credentials - local-only mode`, `[MQTT] disabled - no complete secure configuration`; local safety ran |
| Warnings/errors | No unresolved errors in either build | Wokwi UI reported successful builds; no warning list was exposed by the UI |

The physical build was compiled with no `secrets.h` to verify the safe
local-only fallback. It has not been compiled against real credentials or
tested on an ESP32.

## D. Wokwi verification

| Scenario | Result |
|---|---|
| Saved project reload + simulation restart | **PASS** — title `Koshi FloodGuard 2.1`, same URL, 2.1 source loaded |
| Fail-safe boot at 20 % | **PASS** — barrier CLOSED, startup interlock, opens after 20 s |
| Boot at 83 % (DANGER) | **PASS** — barrier CLOSED, DANGER |
| Boot at 92 % (CRITICAL) | **PASS** — barrier CLOSED, reset latched |
| NORMAL / CAUTION / WARNING / DANGER / CRITICAL | **PASS** — serial transitions at 37/57/79/90–92 % |
| Rapid rise | **PASS** — `Rise 30–33% in 30.1s` |
| WARNING + rapid rise + heavy rain | **PASS** — barrier closed with no state change |
| Different ordering (heavy rain first) | **PASS** — barrier closed with the same reason |
| Remote ACK during CRITICAL | **PASS** — alarm muted, latch remained |
| Local ACK + 20 s recovery | **PASS** — latch cleared, barrier reopened |
| Sensor failure | **PASS** — SENSOR_FAILURE, null fields, closed barrier |
| Wi-Fi off/on | **PASS** — local operation, MQTT reconnect |
| SD write failure | **PASS** — `SD FAULT`, safety and `[DATA]` continued |
| MQTT malformed commands | **PASS** — rejected; exact command accepted |
| Physical mode boot | **PASS** — local-only fallback |

Measured final-build metrics:

```
[METRICS] loop samples=15342 max=105784us avg=404us maxGap=107000us
lockMaxWait=5371us ultraMaxMeasure=20874us ultraMaxCycle=293ms
netConnects=2 netFails=0 netLastConnect=74ms netMaxConnect=812ms
```

The ~105 ms maximum is the DHT one-wire read, not the ultrasonic or network
path. SD writes were moved out of the safety loop after an earlier 232 ms
spike; the final build's observed maximum stayed at ~105–117 ms.

## E. Dashboard

- **LIVE MQTT:** verified at 21 %, NORMAL, barrier OPEN, DHT22 24.0 °C / 45 %,
  rain 90 % context-only, age 0 s.
- **Broker/topics:** `wss://broker.emqx.io:8084/mqtt`;
  `koshi/floodguard2/sim2026/telemetry|events|cmd`; ACK publishes exact
  `{"cmd":"ack"}`.
- **Desktop:** `screenshots/dashboard-live-2.1-desktop.png`.
- **Mobile:** 485 px viewport, no overflow; `screenshots/dashboard-live-2.1-mobile.png`.
- **Stale:** paused simulation → `LIVE STALE · LAST FRAME SHOWN`,
  `20 s since last message`, explicit stale note.
- **DEMO:** `DEMO MODE · SIMULATED`, meta `Local digital twin · simulated`.
- **Health:** 9 rows (water, ultrasonic, rain, DHT, LDR, RTC, SD, Wi-Fi, MQTT)
  with SIMULATED/ONLINE/FAULT/STALE/INITIALIZING.
- **Security:** remote ACK is labelled mute-only; the button disables when the
  firmware reports remote control unavailable; physical HTTP requires a token.
- **Limitation:** the ESP32-served HTTP page still needs Wokwi's paid Private
  Gateway; MQTT is the verified live path.

## F. Test results

Full evidence is in `docs/TESTING.md`.

| Result | Count |
|---|---:|
| PASS — Wokwi execution | 26 |
| PASS — software fault injection | 3 |
| PASS — measured instrumentation | 1 |
| PASS — compile/boot only | 1 |
| BLOCKED | 1 |
| **Total** | **32** |

The blocked test is "startup with sensor failure": the bench fault flags are
RAM-only and reset on reboot, so a true restart with both sensors failed cannot
be produced through the Wokwi UI without editing the diagram. The runtime
equivalent (both faults injected → SENSOR_FAILURE, barrier closed, null data)
passes. Tests 12/32 cannot inspect runtime CSV bytes in Wokwi's upload-only SD
tab; the serial row evidence is provided. Test 20's exact 60 ms timeout branch
was not directly forced; normal ISR capture, fault detection and recovery were
exercised.

## G. Hardware preparation

**Reusable from the existing kit:** Arduino Uno ×6 (not usable as the
controller), DHT11, water-level sensor, rain sensor, LDR, HC-SR04, servo, LCD,
LEDs, buzzer, keypad (unused), resistors, breadboard, jumpers.

**Must purchase:** **ESP32 DevKit C V4** (or ESP32-WROOM-32 DevKit). A separate
regulated 5 V ≥1 A supply for the servo is strongly recommended; a microSD
breakout and DS1307/DS3231 module if not already available.

**Wiring changes from Wokwi:** physical DHT11 on GPIO4 (10 kΩ pull-up) instead
of DHT22 on GPIO15; HC-SR04 ECHO divider; DS1307 level shifting; external servo
power; 3.3 V-safe water/rain/LDR outputs. See `docs/WIRING.md`.

**Security:** copy `firmware/secrets.h.example` to `firmware/secrets.h`, set
Wi-Fi, MQTT TLS host/port/user/password/CA, a unique topic namespace and
`KOSHI_HTTP_CONTROL_TOKEN`, then select `KOSHI_MODE_PHYSICAL`. If the secure
configuration is incomplete, MQTT and remote ACK remain disabled.

**Not yet done:** real-hardware assembly, sensor calibration, TLS broker
connection, physical button validation, enclosure and power validation.

## H. Remaining issues / limitations

1. **DHT read in the safety loop** can block ~100 ms on a one-wire read. It
   does not affect the water path; a dedicated DHT task is the next improvement.
2. **Startup sensor-failure test** is blocked by RAM-only injection flags.
3. **Ultrasonic 60 ms timeout branch** was not directly forced; the normal ISR
   path and fault recovery were verified.
4. **Wokwi SD tab** does not expose runtime CSV contents; serial evidence only.
5. **Private Gateway** is not enabled, so the ESP32 HTTP page was not reached
   from the host. MQTT and the JSON builders are verified.
6. **Physical build** was compiled and booted in Wokwi, not tested on real
   hardware. Physical calibration constants are defaults.
7. **Public MQTT broker** is a demo transport; it is not suitable for real
   safety control. Physical mode requires TLS and authentication.
8. **Wokwi clock** runs slower than wall time under load; the demo uses a
   120 s MQTT keepalive and a 20 s dashboard freshness window.
9. The prototype remains a demonstration, not a certified flood-warning or
   road-safety system.

## I. Screenshots

- `screenshots/dashboard-live-2.1-desktop.png`
- `screenshots/dashboard-live-2.1-mobile.png`
- `screenshots/wokwi-2.1-normal.png` (saved project, NORMAL, open barrier)
- `screenshots/wokwi-2.1-warning.png` (WARNING, open barrier)
- `screenshots/wokwi-2.1-danger.png` (DANGER, closed barrier)
- `screenshots/wokwi-2.1-critical.png` (CRITICAL, closed barrier)
- Existing 2.0 screenshots are retained for historical reference:
  `wokwi-normal-final.png`, `wokwi-danger-80.png`,
  `dashboard-live-desktop.png`, `dashboard-live-mobile.png`.

## J. Release verdict

The 2.1 upgrade is complete for the Wokwi competition environment: the saved
project preserves the original ID, compiles, runs, and demonstrates the new
fail-safe startup, continuous barrier interlocks, non-blocking ultrasonic
path, network isolation, strict mute-only remote ACK, sensor health and
invalid-data handling. The physical build is prepared and compile-checked but
requires real-hardware validation before any deployment.
