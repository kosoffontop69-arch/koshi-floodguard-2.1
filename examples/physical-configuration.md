# Physical Configuration Example

This is a sanitized checklist and configuration sketch for a real ESP32
build. It contains **no real credentials**. Fill in your own values locally.

## 1. Select the physical build mode

In `firmware/koshi_floodguard/koshi_floodguard.ino`, in the configuration section:

```cpp
#ifndef KOSHI_BUILD_MODE
#define KOSHI_BUILD_MODE KOSHI_MODE_PHYSICAL
#endif
```

The physical mode selects:

- DHT11 on **GPIO4** (10 kΩ pull-up to 3.3 V)
- water input on **GPIO34** (analog water-level sensor)
- rain input on **GPIO35** (FC-37/YL-83 AO)
- LDR on **GPIO32**
- the same I²C, servo, LED, buzzer, button and microSD pins as the Wokwi build

Do not compile physical mode into the official Wokwi project.

## 2. Create the local secrets file

Copy:

```
firmware/koshi_floodguard/secrets.h.example → firmware/koshi_floodguard/secrets.h
```

Fill in your own values:

```cpp
#define KOSHI_WIFI_SSID "REPLACE_WITH_YOUR_WIFI_SSID"
#define KOSHI_WIFI_PASS "REPLACE_WITH_YOUR_WIFI_PASSWORD"

#define KOSHI_MQTT_HOST "REPLACE_WITH_YOUR_BROKER_HOST"
#define KOSHI_MQTT_PORT 8883
#define KOSHI_MQTT_USER "REPLACE_WITH_BROKER_USERNAME"
#define KOSHI_MQTT_PASS "REPLACE_WITH_BROKER_PASSWORD"
#define KOSHI_MQTT_CA_CERT R"EOF(
-----BEGIN CERTIFICATE-----
...your broker's CA certificate...
-----END CERTIFICATE-----
)EOF"

#define KOSHI_TOPIC_NAMESPACE "koshi/floodguard2/your-site-01"
#define KOSHI_HTTP_CONTROL_TOKEN "REPLACE_WITH_A_LONG_RANDOM_TOKEN"
```

Do not commit `secrets.h`, `.env`, certificates with private keys, or browser
profiles. The packaged `.gitignore` excludes them.

## 3. Calibration constants

In the firmware configuration section, measure and set:

```cpp
constexpr int WATER_RAW_DRY = ...;   // your sensor in air
constexpr int WATER_RAW_WET = ...;   // your sensor at 100 %
constexpr bool WATER_INVERTED = false;
constexpr int RAIN_RAW_DRY = ...;    // dry module
constexpr int RAIN_RAW_WET = ...;    // fully wet module
constexpr int LDR_DAY_MAX_RAW = ...;
constexpr int LDR_LOW_MAX_RAW = ...;
```

Use `docs/SENSOR_CALIBRATION.md` for the procedure. The values in the firmware
are starting points, not measured values for your hardware.

## 4. Ultrasonic geometry

Measure the distance from the sensor to the empty surface and to the 100 %
level:

```cpp
constexpr float CHANNEL_EMPTY_CM = 100.0f;
constexpr float CHANNEL_FULL_CM = 10.0f;
```

The firmware maps distance to a percentage and rejects invalid echoes. A
missing echo is a fault, never a fake zero.

## 5. Security checklist

- [ ] `secrets.h` created and git-ignored.
- [ ] MQTT over TLS with a valid CA certificate; verification on.
- [ ] Broker credentials set; no anonymous access.
- [ ] Unique `KOSHI_TOPIC_NAMESPACE`.
- [ ] Long random `KOSHI_HTTP_CONTROL_TOKEN`.
- [ ] Remote ACK remains mute-only; local button is the reset authority.
- [ ] Serial console is local-only.
- [ ] Public demo broker/namespace is not used for real control.

## 6. First-boot checks

1. Serial at 115200 shows `[RTC]`, `[SD]`, `[WIFI]`, `[MQTT]`, and
   `[RTOS] network task started`.
2. Send `metrics`; the safety-loop average should be well under one second.
3. Verify each warning state and the barrier direction.
4. Press the local ACK button; confirm the mute/reset behaviour.
5. Remove Wi-Fi: local warnings and logging must continue.
6. Remove the SD card: `SD FAULT` must appear, safety must continue.
7. Disconnect each water sensor in turn: degraded mode, then SENSOR_FAILURE
   when both are invalid.
8. Reboot at 20 %, 80 % and 95 %: the barrier starts CLOSED and only opens
   after the 20 s recovery gate.

## 7. Dashboard token

In physical mode, `POST /api/ack` requires the `X-Koshi-Token` header. The
embedded ESP32 dashboard prompts for the token when it receives a 401 and
stores it in `sessionStorage` for that browser session.

The external `dashboard/index.html` is intended for the MQTT demo; for a
physical deployment, use the ESP32-served page on your local network or add a
token field to your own dashboard copy. Never place the token in a public
page, screenshot or repository.

