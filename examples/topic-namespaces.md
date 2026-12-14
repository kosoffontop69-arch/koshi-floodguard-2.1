# MQTT Topic Namespaces

The official Wokwi demo uses:

```
koshi/floodguard2/sim2026/telemetry
koshi/floodguard2/sim2026/events
koshi/floodguard2/sim2026/cmd
```

The broker (`broker.emqx.io`) and the namespace are **public**. Every copy
that uses the same namespace publishes into the same topics, so dashboards
can receive another team's data and a command can reach the wrong device.

## 1. Choose a unique namespace

Use lowercase letters, digits and hyphens. Keep it short and specific:

```
koshi/floodguard2/<team-or-site>-<device-id>
```

Examples (replace with your own, not real credentials):

| Team / site | Namespace |
|---|---|
| Kathmandu school A, device 1 | `koshi/floodguard2/kathmandu-a-01` |
| Biratnagar school B, device 2 | `koshi/floodguard2/biratnagar-b-02` |
| Competition demo table 3 | `koshi/floodguard2/demo-table-03` |
| Personal test | `koshi/floodguard2/yourname-test-01` |

Avoid:

- spaces, uppercase, `#`, `+`, `$`
- the default `sim2026` for independent installations
- personal names, phone numbers or email addresses
- credentials or site secrets in the topic name

## 2. Configure the firmware

The topic macros derive from one prefix:

```cpp
#ifndef KOSHI_TOPIC_NAMESPACE
#define KOSHI_TOPIC_NAMESPACE "koshi/floodguard2/sim2026"
#endif
```

### Wokwi copy

Change the default string in `firmware/koshi_floodguard/koshi_floodguard.ino`:

```cpp
#define KOSHI_TOPIC_NAMESPACE "koshi/floodguard2/your-team-01"
```

The three topics become:

```
koshi/floodguard2/your-team-01/telemetry
koshi/floodguard2/your-team-01/events
koshi/floodguard2/your-team-01/cmd
```

### Physical build

Put the override in `firmware/koshi_floodguard/secrets.h` instead of editing the public
default:

```cpp
#define KOSHI_TOPIC_NAMESPACE "koshi/floodguard2/your-site-01"
```

`secrets.h` is git-ignored. Do not commit it.

## 3. Configure the dashboard

1. Open `dashboard/index.html`.
2. In **Topic prefix**, enter exactly the same namespace:
   `koshi/floodguard2/your-team-01`.
3. Click **RECONNECT LIVE**.
4. The dashboard subscribes to `<prefix>/telemetry` and `<prefix>/events`
   and publishes ACK to `<prefix>/cmd`.

The topic field is stored in the browser's `localStorage` for convenience.
It is not sent anywhere except the MQTT broker.

## 4. Verify synchronization

1. Open the Wokwi Serial Monitor. The boot log prints:
   `[MQTT] topic koshi/floodguard2/your-team-01`.
2. Confirm the dashboard badge becomes **LIVE · WOKWI ESP32** and the age is
   small.
3. Send `status` in the Serial Monitor; the dashboard should update.
4. If the dashboard stays **WAITING** or **LIVE STALE**, compare the prefix
   character-for-character (a trailing slash is stripped by the dashboard).

## 5. Multiple devices on one dashboard

The current dashboard subscribes to one prefix at a time. For multiple
devices, either:

- use one dashboard window per namespace, or
- extend the dashboard to subscribe to a list of prefixes (a code change; keep
  the UI labels honest).

Do not put two devices on the same namespace unless you intend them to share
telemetry and commands.

## 6. Security note

A unique namespace reduces accidental cross-talk; it is **not** authentication.
The public broker is a demonstration service. A physical deployment must use
MQTT over TLS, broker credentials, a private namespace and a CA certificate.
Remote ACK remains mute-only and cannot clear the critical latch or open the
barrier.
