# MQTT Reference — Koshi FloodGuard 2.1

This is the single reference for the live-telemetry link. The firmware,
dashboard and examples all use the same namespace.

## 1. Broker and transport

| Path | Endpoint | Used by |
|---|---|---|
| MQTT over WebSocket | `wss://broker.emqx.io:8084/mqtt` | `dashboard/index.html` (default) |
| MQTT over WebSocket (alternate) | `wss://broker.hivemq.com:8884/mqtt` | dashboard broker selector |
| MQTT TCP (Wokwi demo) | `broker.emqx.io:1883` | Wokwi ESP32 (`KOSHI_MODE_WOKWI`) |
| MQTT over TLS (physical) | host/port from `secrets.h` (default 8883) | physical ESP32 |

`broker.emqx.io` is a free public demonstration broker. It provides no
confidentiality, authentication or delivery guarantee. Do not use it for real
safety control.

## 2. Topics

Default namespace: `koshi/floodguard2/sim2026`

| Topic | Direction | Payload | Rate |
|---|---|---|---|
| `<prefix>/telemetry` | ESP32 → dashboard | status JSON (below) | every 2 s |
| `<prefix>/events` | ESP32 → dashboard | event JSON | on state/barrier/ACK/sensor events |
| `<prefix>/cmd` | dashboard → ESP32 | exact `{"cmd":"ack"}` | operator action |

The firmware subscribes only to `<prefix>/cmd`. The dashboard subscribes to
`<prefix>/telemetry` and `<prefix>/events` in one subscribe request. No other
subscriptions are created.

## 3. Telemetry payload

A JSON object built by `buildStatusJson()`. Representative shape (values are
synthetic):

```json
{
  "system": "KOSHI FLOODGUARD 2.1",
  "version": "2.1.0",
  "mode": "SIMULATION",
  "source": "WOKWI_ESP32",
  "waterLevel": 57,
  "fusedValid": true,
  "waterPotLevel": 57,
  "waterRaw": 2330,
  "waterValid": true,
  "ultrasonicDistance": 50,
  "ultrasonicWaterLevel": 56,
  "ultrasonicValid": true,
  "rainfall": 10,
  "rainLabel": "DRY",
  "temperature": 24.0,
  "humidity": 45.0,
  "dhtValid": true,
  "lightLevel": 76,
  "lightRaw": 1001,
  "lightLabel": "DAYTIME",
  "warning": "WARNING",
  "rapidRise": false,
  "riseRate": 0.0,
  "sensorMismatch": false,
  "sensorFailure": false,
  "levelSource": "POT_MAX",
  "degradedMode": false,
  "trustedSensor": "BOTH",
  "barrier": "OPEN",
  "barrierAngle": 15,
  "barrierReason": "Normal operation",
  "startupInterlock": false,
  "recoveryActive": false,
  "recoveryRemaining": 0,
  "warningCombination": false,
  "criticalReset": false,
  "alarmMuted": false,
  "sensorHealth": "OK",
  "waterSensorStatus": "SIMULATED",
  "ultrasonicStatus": "SIMULATED",
  "dhtStatus": "SIMULATED",
  "rainStatus": "SIMULATED",
  "lightStatus": "SIMULATED",
  "wifi": "CONNECTED",
  "ip": "10.0.0.42",
  "rssi": -61,
  "sdCard": "READY",
  "rtc": "ONLINE",
  "mqtt": "CONNECTED",
  "remoteControl": true,
  "remoteAckMode": "MUTE_ONLY",
  "loopMaxUs": 105784,
  "loopAvgUs": 404,
  "loopGapMaxUs": 107000,
  "ultraMaxMeasureUs": 20874,
  "ultraMaxCycleMs": 293,
  "netMaxConnectMs": 812,
  "netConnectAttempts": 2,
  "netConnectFailures": 0,
  "timestamp": "2026-12-13 22:30:00",
  "uptime": 15342,
  "injectedFault": "NONE"
}
```

- Invalid water/ultrasonic/temperature/humidity values are `null`, never `0`.
- `source` is `WOKWI_ESP32` or `PHYSICAL_ESP32`.
- `mode` is `SIMULATION` or `PHYSICAL`.
- The payload is typically 1.3–1.6 KB at 2 s intervals (about 0.7 KB/s while
  the demo is running). QoS 0 and no retain keep broker load minimal.

## 4. Event payload

```json
{
  "source": "WOKWI_ESP32",
  "ts": "2026-12-13 22:30:05",
  "type": "STATE",
  "severity": "WARN",
  "water": 57,
  "desc": "CAUTION -> WARNING (water 57%)"
}
```

`severity` is one of `INFO`, `WARN`, `DANGER`, `CRITICAL`, `FAULT`. The event
is published only when an event is added (state transition, barrier movement,
sensor mismatch/rise/clear, ACK, Wi-Fi/MQTT recovery, SD recovery, bench
test). Events are not retried; a broker outage does not stop local logging.

## 5. Command payload and security

The only accepted command is exactly:

```json
{"cmd":"ack"}
```

The parser accepts optional JSON whitespace but rejects:

- a different topic,
- an empty payload or one longer than 96 bytes,
- any other key, value, type or trailing data,
- payloads such as `ack`, `{"cmd":"reset"}` or `{"cmd":"ack","x":1}`.

The command is queued to the safety loop. Remote ACK is **MUTE-ONLY**:

- it can mute/unmute the audible alarm for 60 s,
- it cannot clear the critical-reset latch,
- it cannot change a threshold,
- it cannot open the barrier.

The local button or serial `ack` is the only critical-reset authority.

## 6. Connection lifecycle

### Firmware

- Connects only when Wi-Fi is up and the MQTT configuration is complete.
- Retries every 15 s.
- Client ID: `koshi-fg21-<chip4>-<boot4>`. The per-boot token stops two
  simulator windows (or a reconnect racing the broker's session expiry) from
  kicking each other.
- Keepalive 120 s (tolerates Wokwi's slowed clock), socket timeout 3 s.
- Subscribes to the command topic after a successful connect.
- Publishes a status frame immediately on connect, then every 2 s.
- Prints a 30 s `[MQTT] diag` line with client, topic, payload length,
  publish OK/fail counts, reconnect count and last-success age.
- A broker outage never blocks the safety loop; Wi-Fi/MQTT/HTTP/SD writes run
  in the network task on core 0.

### Dashboard

- Reconnects every 4 s with an 8 s connect timeout.
- Uses a random `koshi-dash-<hex>` client ID.
- A generation token ignores late events from a superseded client, so a
  reconnect cannot leave the badge in the old state.
- Treats a frame as fresh for 20 s. After that it shows **LIVE STALE** and the
  age, while continuing to show the last frame explicitly labelled stale.
- A connected broker with no ESP32 frames shows **WAITING FOR DEVICE** and an
  actionable hint (hidden Wokwi tab or a stalled Wi-Fi association).

## 7. Unique namespaces

The default namespace is shared. For an independent installation, change the
firmware prefix and the dashboard topic field together:

```cpp
#define KOSHI_TOPIC_NAMESPACE "koshi/floodguard2/your-team-01"
```

The three topics become:

```
koshi/floodguard2/your-team-01/telemetry
koshi/floodguard2/your-team-01/events
koshi/floodguard2/your-team-01/cmd
```

Put the override in `firmware/koshi_floodguard/secrets.h` for a physical
build. In the dashboard, enter the same prefix in **Topic prefix** and click
**RECONNECT LIVE**. A unique namespace prevents accidental cross-talk; it is
not authentication.

## 8. Manual test commands

With `mosquitto_pub`/`mosquitto_sub` (or any MQTT client):

```bash
# Watch telemetry
mosquitto_sub -h broker.emqx.io -t 'koshi/floodguard2/sim2026/telemetry' -v

# Send a valid mute-only ACK
mosquitto_pub -h broker.emqx.io -t 'koshi/floodguard2/sim2026/cmd' -m '{"cmd":"ack"}'

# Verify a malformed ACK is rejected (watch the serial console)
mosquitto_pub -h broker.emqx.io -t 'koshi/floodguard2/sim2026/cmd' -m '{"cmd":"reset"}'
```

For a test namespace, replace `sim2026` with your own prefix and point the
dashboard at the same prefix. Never publish test data into the official
namespace during a demonstration.

## 9. Physical deployment requirements

- MQTT over TLS on port 8883 with a CA certificate.
- Broker username/password; no anonymous access.
- A private, unique namespace.
- `KOSHI_HTTP_CONTROL_TOKEN` set to a long random value for the HTTP API.
- Remote ACK remains mute-only; the local button is the reset authority.
- Keep `secrets.h` out of git, screenshots and logs.

If the secure configuration is incomplete, the firmware deliberately disables
MQTT and remote ACK and continues local safety monitoring.
