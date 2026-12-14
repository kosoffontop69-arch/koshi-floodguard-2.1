# Licence Status — Koshi FloodGuard 2.1

## Project licence

**No open-source licence has been granted for this project. All rights are
reserved by the project owner.**

The source code, firmware, circuit diagram, documentation and screenshots are
published for evaluation, competition review, education and team
collaboration. Public visibility is **not** an open-source licence and does not
grant permission to relicense, sell or redistribute the project as a
commercial product.

This repository intentionally does **not** contain a `LICENSE` file. Adding an
MIT, Apache, GPL or other licence is a decision for the project owner.

## What recipients may do

Unless the project owner grants broader permission in writing:

- Read, inspect and learn from the source.
- Run the Wokwi simulation and the local dashboard.
- Build and test a physical prototype for personal, team or competition use.
- Make local modifications for your own team, keeping this notice.
- Share a link to the unmodified repository with other students or teachers
  for evaluation.

## What recipients may not do

- Present the project as their own original work.
- Relicense or sell the project or a derived product.
- Remove this notice or the safety disclaimer.
- Present the prototype as a certified flood-warning or road-safety system.

## Third-party components

This project uses third-party libraries and assets that remain under their own
licences and copyrights. They are not covered by the project owner's terms.

| Component | Where | Notes |
|---|---|---|
| LiquidCrystal I2C | Wokwi Library Manager / Arduino | Third-party Arduino library |
| DHT sensor library for ESPx | Wokwi Library Manager / Arduino | Third-party Arduino library |
| RTClib | Wokwi Library Manager / Arduino | Adafruit/third-party library |
| ESP32Servo | Wokwi Library Manager / Arduino | Third-party Arduino library |
| PubSubClient | Wokwi Library Manager / Arduino | Third-party Arduino library |
| mqtt.js (`dashboard/vendor/mqtt.min.js`) | Bundled for offline dashboard use | Third-party JavaScript library |
| Arduino-ESP32 core | Arduino board package | Espressif / Arduino |
| Wokwi simulator | Web service | Subject to Wokwi's terms |

Check the upstream repositories for the exact licence text of each dependency
before redistributing a modified bundle. Do not assume that this project's
lack of a licence changes a third-party licence.

## Secrets and personal data

The repository excludes `secrets.h`, `.env` files, keys, certificates and
personal data. `firmware/koshi_floodguard/secrets.h.example` contains
placeholders only. Never commit real credentials.

## Contact

For licensing or reuse permission, contact the project owner through the
channel by which you received this project. Do not send credentials or
personal data in a licensing request.
