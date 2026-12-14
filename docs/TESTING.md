# TESTING — Koshi FloodGuard 2.1 (32 scenarios)

**Test date:** 2026-12-13
**Build:** `FW_VERSION 2.1.0`, Wokwi simulation mode
**Wokwi project:** https://wokwi.com/projects/483296757987164161
**Serial console:** 115200 baud, timestamps from the DS1307

## Status legend

| Code | Meaning |
|---|---|
| **PASS-W** | Executed in the Wokwi simulator; serial/UI evidence supports the result |
| **PASS-S** | Executed using the firmware's software fault injection (bench commands) |
| **PASS-M** | Measured from the running firmware's instrumentation |
| **PASS-C** | Compiled and booted; not exercised on real hardware |
| **BLOCKED** | Could not be executed in Wokwi; reason stated |

**Result: 26 PASS-W, 3 PASS-S, 1 PASS-M, 1 PASS-C, 1 BLOCKED (32 total).**

All tests were run on the saved 2.1 firmware in the existing project. The
simulator's clock runs slower than wall time under load; times shown are the
firmware's RTC/serial timestamps.

---

## A. Existing 14 scenarios

### 1. Normal — PASS-W
Start from boot/reset with water ~20 %. The barrier is CLOSED during the
startup interlock and opens only after the 20 s safe-recovery gate. Serial:
`[STATUS] state=NORMAL water=20% ... barrier=CLOSED startup=true` then
`[BARRIER] OPEN - Startup checks complete: 20 s stable - barrier reopened`.
Green LED, no alarm.

### 2. Caution — PASS-W
Raise water to ~40 %. Serial: `NORMAL -> CAUTION (water 37%)`. Yellow LED,
short periodic beep.

### 3. Warning — PASS-W
Raise water to ~60 %. Serial: `CAUTION -> WARNING (water 57%)`. Flashing
yellow, repeated beeps, barrier stays OPEN (no independent closure condition).

### 4. Danger — PASS-W
Raise water to ~80 %. Serial: `WARNING -> DANGER (water 79%)`; barrier
CLOSED, red LED, fast alarm. A restart at 83 % also produced DANGER with the
barrier already closed (test 15).

### 5. Critical — PASS-W
Raise water to ~92 %. Serial: `DANGER -> CRITICAL (water 90–92%)`; red
flashing, critical reset latched (`criticalReset=true`), barrier CLOSED.

### 6. Rapid rise — PASS-W
Step the water input from ~20 % to ~57 %. Serial:
`RAPID_RISE | WARN | Rise 33% in 30.1s` (also `Rise 30% in 30.1s` in a second
run). The advisory is independent of the level state and clears after its hold
time: `RAPID_RISE | INFO | Rapid-rise advisory cleared`.

### 7. Heavy rain alone — PASS-W
Rain 90 %, water ~20 %. State stayed **NORMAL**; the CSV row shows
`rainfall=90` with `warning_state=NORMAL`. Rain remains context only.

### 8. Sensor mismatch — PASS-W
With water pot 57 % and ultrasonic 21 %, serial:
`SENSOR | WARN | Sensors disagree by 36% (limit 20%)`; 62 % and 71 % were also
observed at higher pot values. The higher valid reading drove the state; no
averaging. It cleared after agreement: `Pot and ultrasonic readings agree
again`.

### 9. Alarm acknowledgement — PASS-W
Local `ack`/button toggles the 60 s mute; visuals and the barrier are
unchanged. Remote `ack remote` (and MQTT `{"cmd":"ack"}`) is MUTE-ONLY and
cannot clear the critical latch (test 25).

### 10. Recovery — PASS-W
After a CRITICAL event, water was returned to ~21 %. Local `ack` cleared the
latch: `Critical reset acknowledged locally - 20 s stability check started`;
the serial CSV showed `recovery_remaining=20` then `10`, followed by
`[BARRIER] OPEN - Stable safe level for 20 s - barrier reopened`.

### 11. Sensor failure — PASS-S
`fault water on` then `fault ultra on`. Serial:
`NORMAL -> SENSOR_FAILURE (water 0%)`; barrier CLOSED; CSV fields became
empty with `fused_valid=0`, `pot_valid=0`, `ultrasonic_valid=0`. Clearing the
faults restored normal operation. Invalid data was never written as zero.

### 12. Data logging — PASS-W (simulator limitation)
Every 10 s the serial console printed a 29-column `[DATA]` row; events printed
`[EVENT]` rows. `[SD] card ready` and no write errors appeared. Wokwi's web SD
Card tab is upload-only, so the runtime file contents could not be browsed in
the browser; the serial rows are the evidence.

### 13. Wi-Fi failure — PASS-W
`wifi off`: `WIFI | WARN | Wi-Fi disabled for bench test - local monitoring
continues`, `MQTT | WARN | MQTT disconnected - local monitoring continues`.
The barrier, LCD, LEDs, buzzer and `[DATA]` logging continued. `wifi on`
reconnected Wi-Fi and MQTT (`MQTT live telemetry connected`).

### 14. Mobile dashboard — PASS-W
The 2.1 dashboard was loaded at a 485 px viewport. The layout reflowed to one
column, metrics stacked two-wide, the health grid became a single column, and
no horizontal overflow appeared. Screenshot:
`screenshots/dashboard-live-2.1-mobile.png`.

---

## B. Startup safety (new in 2.1)

### 15. Startup at DANGER — PASS-W
Water was set to 83 %, then the simulation was restarted. Boot serial:
`state=NORMAL water=83% ... barrier=CLOSED startup=true`, followed by
`NORMAL -> DANGER (water 83%)`. The barrier stayed CLOSED; no opening occurred
during or after startup. The startup interlock remained until the safe
conditions were met.

### 16. Startup at CRITICAL — PASS-W
Water was set to 92 %, then restarted. Boot serial:
`state=NORMAL water=92% ... barrier=CLOSED startup=true`, followed by
`NORMAL -> CRITICAL (water 92%)`. Barrier CLOSED; reset latched.

### 17. Startup with sensor failure — BLOCKED
The bench fault flags are RAM-only and are cleared by a reboot, so a true
"restart with both sensors failed" cannot be produced through the Wokwi UI
without editing the diagram. The **runtime equivalent** was executed and
passed: `fault water on` + `fault ultra on` → SENSOR_FAILURE with the barrier
CLOSED and `fusedValid=false`; clearing the faults restored operation. Code
review confirms the same branch runs after the 3 s startup grace. This remains
a known test gap.

---

## C. Warning interaction (new in 2.1)

### 18. WARNING, then rapid rise, then heavy rain — PASS-W
At water 57 % the state was WARNING. Rapid rise became active. Rainfall was
then set to 90 %. The barrier closed while the state remained WARNING:
`BARRIER | DANGER | Barrier CLOSED: warning + rapid rise + heavy rain`.
This is the continuous-interlock fix: no state transition was needed.

### 19. Different event ordering — PASS-W
A second run set heavy rain first, then stepped water from 19 % to 57 %.
Rapid rise triggered (`Rise 30% in 30.1s`) and the barrier closed with the
same reason (`warning + rapid rise + heavy rain`) around the
CAUTION→WARNING transition. Both orderings produced a closed barrier; the
continuous evaluator is deterministic. The first ordering (test 18) is the
critical regression case.

---

## D. Sensor acquisition (new in 2.1)

### 20. Ultrasonic timeout — PASS-S (partial)
`fault ultra on` forced the ultrasonic invalid immediately; the firmware
reported `ultraValid=false`, `distance=null`, and the barrier/health reflected
the fault. Clearing it restored valid readings. The 60 ms ISR timeout branch
itself was not directly forced in Wokwi; it is bounded and code-reviewed, and
the normal ISR path was exercised continuously.

### 21. Ultrasonic responsiveness — PASS-M
`metrics` on the running 2.1 build:
`loop samples=15342 max=105784us avg=404us maxGap=107000us
lockMaxWait=5371us ultraMaxMeasure=20874us ultraMaxCycle=293ms`.
The ultrasonic never blocks the loop; the remaining ~105 ms maximum is the
DHT one-wire read, not the ultrasonic path.

---

## E. Networking and security (new in 2.1)

### 22. MQTT broker unavailable — PASS-W
The serial log showed `MQTT connection lost` / `MQTT disconnected - local
monitoring continues`, followed by automatic reconnect. The safety loop kept
running; the network connect attempt was measured at up to 812 ms **in the
network task** with no effect on the safety loop.

### 23. Wi-Fi disconnection — PASS-W
See test 13. Local operation and logging continued; `wifi on` restored Wi-Fi
and MQTT.

### 24. Invalid MQTT command — PASS-W
A separate MQTT client published to the command topic:
`ack` → `[MQTT] command rejected - expected {"cmd":"ack"}, got: ack`;
`{"cmd":"reset"}` and `{"cmd":"ack","x":1}` were rejected by the strict
parser; `{"cmd":"ack"}` was accepted and queued. The safety loop then logged
`Remote ACK ignored - no active warning`.

### 25. Remote safety restriction — PASS-W / PASS-S
During CRITICAL, `ack remote` produced
`Remote ACK muted alarm; critical reset remains latched (local ACK required)`;
`status` still showed `criticalReset=true` and `barrier=CLOSED`. The MQTT path
was separately verified to queue only the exact `{"cmd":"ack"}` command. A
local `ack` was required to clear the latch.

### 26. Invalid ultrasonic sample — PASS-W
During `fault ultra on`, the CSV row contained an empty ultrasonic distance
and level with `ultrasonic_valid=0`; JSON `ultrasonicDistance` is `null`. The
dashboard treats it as a gap, not a zero. No false water-level drop was drawn.

### 27. Stale telemetry — PASS-W
Pausing the Wokwi simulation stopped telemetry. The dashboard changed to
`LIVE STALE · LAST FRAME SHOWN` and showed
`20 s since last message ... STALE — values are the last received frame.`
It did not present the old frame as live.

### 28. DEMO separation — PASS-W
Clicking DEMO produced `DEMO MODE · SIMULATED` and
`Local digital twin · simulated ... uptime ...`; the metrics switched to the
demo values (20 %, 82 cm, 10 % rain). Returning to LIVE MQTT restored the
Wokwi values. No demo value was labelled live.

---

## F. Hardware configuration (new in 2.1)

### 29. Physical DHT11 configuration — PASS-C
The firmware was switched to `KOSHI_MODE_PHYSICAL` and compiled in Wokwi.
It booted with `[WIFI] no credentials - local-only mode`,
`[MQTT] disabled - no complete secure configuration`, and normal local safety
behaviour. This verifies compilation and the local-only fallback, **not** a
real DHT11 read. Real hardware was not tested.

### 30. Wokwi DHT22 configuration — PASS-W
The restored `KOSHI_MODE_WOKWI` build reported DHT22 24.0 °C / 45 % RH, valid,
on GPIO15. The 2.0 verified configuration remains intact.

---

## G. Data logging (new in 2.1)

### 31. SD write error — PASS-S
`fault sd on` made `status` report `sd=FAULT` and `faults=SD`; `[DATA]` rows
continued to print every 10 s and the safety loop remained NORMAL. `fault sd
off` restored logging. The failure did not stop monitoring.

### 32. Valid data logging — PASS-W (simulator limitation)
29-column sensor rows and 12-column event rows were printed continuously with
no write errors; CSV writes run in the network task. As in test 12, the Wokwi
SD tab cannot browse runtime contents, so the file bytes were not inspected
in the browser.

---

## Evidence excerpts

```
[STATUS] state=NORMAL water=83% ... barrier=CLOSED startup=true ...
[EVENT] ... STATE | DANGER | NORMAL -> DANGER (water 83%)

[EVENT] ... RAPID_RISE | WARN | Rise 33% in 30.1s
[EVENT] ... BARRIER | DANGER | Barrier CLOSED: warning + rapid rise + heavy rain

[EVENT] ... ACK | WARN | Remote ACK muted alarm; critical reset remains latched
[ACK] remote: critical reset remains latched
[STATUS] ... barrier=CLOSED ... criticalReset=true
[EVENT] ... ACK | INFO | Critical reset acknowledged locally - 20 s stability check started
[EVENT] ... BARRIER | INFO | Stable safe level for 20 s - barrier reopened

[MQTT] command rejected - expected {"cmd":"ack"}, got: ack
[MQTT] valid remote ACK queued for the safety loop

[METRICS] loop samples=15342 max=105784us avg=404us maxGap=107000us
lockMaxWait=5371us ultraMaxMeasure=20874us ultraMaxCycle=293ms
netConnects=2 netFails=0 netLastConnect=74ms netMaxConnect=812ms
```

## Honest gaps

- Test 17 startup-with-sensor-failure is blocked by RAM-only fault flags; the
  runtime equivalent passes.
- Test 20's 60 ms timeout branch was not directly forced; normal ISR capture,
  fault detection and recovery were exercised.
- Tests 12 and 32 cannot inspect runtime CSV bytes in Wokwi's web SD tab.
- Test 22 observed a broker disconnect/reconnect, not a full broker outage.
- Test 29 is a compile/boot check only; no real DHT11 or ESP32 hardware was
  available.
- The physical build's water/rain/LDR calibration values are defaults, not
  measured values from a real sensor.
- Startup and sensor-failure tests were run on the 2.1 build immediately
  before the final storage-queue refactor. That refactor only moved CSV writes
  off the safety loop and did not change classification or barrier logic. The
  final build re-verified NORMAL, the warning combination, Wi-Fi loss/recovery,
  SD failure and the dashboard; timing numbers are from the final build.

## Reproduce quickly

1. Open the Wokwi project and start the simulation; the initial state is
   NORMAL, barrier CLOSED during the startup interlock, then OPEN after 20 s.
2. Open `dashboard/index.html`; wait for `LIVE · WOKWI ESP32`.
3. Step the water input through 40/65/80/95 % (pot raw 410/665/819/973;
   ultrasonic 64/42/28/15 cm) and observe CAUTION/WARNING/DANGER/CRITICAL.
4. At WARNING, let rapid rise trigger, then set rain to 90 %; confirm the
   barrier closes without a state change.
5. Send `ack remote` during CRITICAL; confirm the latch remains. Return to
   20 %, send local `ack`, wait 20 s, confirm OPEN.
6. Send `fault ultra on`, then `fault water on`, then `fault clear`; observe
   FAULT / SENSOR FAILURE / recovery.
7. Send `fault sd on`; confirm `SD FAULT` while `[DATA]` continues; send
   `fault sd off`.
8. Send `wifi off`; observe STALE/DISCONNECTED and local logging; `wifi on`
   restores LIVE.

---

## Post-cleanup verification (2026-12-14)

This pass verifies the 2.1.2 workspace/dashboard cleanup. It does not replace
the 32-scenario Wokwi evidence above.

### Workspace and static checks

| Check | Result |
|---|---|
| Working tree | 33 files, 3.5 MB (excluding `.git`) |
| `node --check dashboard/app.js` | **PASS** |
| `python -m json.tool wokwi/diagram.json` | **PASS** |
| Local Markdown links | **PASS** — 0 broken relative links |
| Secret scan (private keys, AWS/GitHub tokens) | **PASS** — 0 hits |
| Personal absolute-path scan | **PASS** — 0 hits |

### Firmware compilation

| Item | Value |
|---|---|
| Toolchain | `arduino-cli 1.6.0`, `esp32:esp32` core 4.0.0 |
| FQBN | `esp32:esp32:esp32` |
| Build mode | `KOSHI_MODE_WOKWI` (default) |
| Result | **PASS** |
| Flash | 1,156,513 bytes (88% of 1,310,720) |
| Global RAM | 58,556 bytes (17% of 327,680) |
| Project-code errors/warnings | None after removing the duplicate ISR attribute |

The only remaining compiler notice is the third-party LiquidCrystal I2C
library's AVR-architecture metadata; the library compiles and runs on ESP32
and is the same library used by the Wokwi project.

### Wokwi project

- Project `483296757987164161` still resolves and is titled
  **Koshi FloodGuard 2.1**.
- The saved 2.1.0 sketch was extracted from the project page and matched the
  pre-cleanup repository firmware byte-for-byte.
- The repository diagram is unchanged from the verified 2.1.0 circuit; the
  saved project reports the same 34 items (20 components + 14 text labels)
  and 51 connections. The prior release record contains the matching
  canonical diagram hash.
- The 2.1.2 cleanup removes unused symbols and fixes the physical-mode event
  label. Wokwi-mode behaviour is unchanged, so the online project was not
  re-saved.

### Dashboard (local Chrome, served on `localhost:8099`)

| Check | Result |
|---|---|
| DEMO badge, DEMO button active, simulated health rows | **PASS** |
| NORMAL / DANGER / CRITICAL / SENSOR FAILURE scenarios | **PASS** — correct state, flags and barrier |
| No false "ALL CLEAR" at DANGER/CRITICAL | **PASS** — shows `DANGER LEVEL` / `CRITICAL RESET` |
| Local ACK clears the latch, 20 s recovery, barrier reopens | **PASS** |
| LIVE MQTT on a unique test namespace | **PASS** — `LIVE · WOKWI ESP32`, 57%, WARNING, 0 s age |
| Exact ACK publish | **PASS** — subscriber received `{"cmd":"ack"}` on the test `/cmd` topic |
| Publisher stopped -> LIVE STALE | **PASS** — `LIVE STALE · LAST FRAME SHOWN`, 20 s age, explicit stale note |
| Event list | **PASS** — synthetic live events and LINK event displayed |
| Mobile layout at 500 px | **PASS** — 2-column metrics, 1-column health, no horizontal overflow |
| Browser console | **PASS** — only `[kf-mqtt]` info messages; no errors |

The test telemetry used `koshi/floodguard2/cleantest-20261213`, not the
official `sim2026` namespace.
