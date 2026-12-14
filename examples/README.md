# Configuration Examples

This folder contains sanitized, non-secret configuration examples. Nothing
here is a real credential.

| File | Purpose |
|---|---|
| [`topic-namespaces.md`](topic-namespaces.md) | Assign a unique MQTT namespace per team/device and keep firmware + dashboard synchronized |
| [`physical-configuration.md`](physical-configuration.md) | Physical build-mode, pin, calibration and secrets checklist |

The actual credential template is `firmware/koshi_floodguard/secrets.h.example`. Copy it to
`firmware/koshi_floodguard/secrets.h` for a physical build, fill in your own values, and never
commit or share that file.

The official Wokwi demo keeps the default namespace
`koshi/floodguard2/sim2026`. Only change it for your own copy, and change both
the firmware and the dashboard together.
