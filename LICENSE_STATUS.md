# Licence Status — Koshi FloodGuard 2.1

## Project licence

**No open-source licence has been authorized for this project.**

The source code, firmware, circuit diagram, documentation and screenshots are
provided for evaluation, competition review, education and team collaboration.
No permission is granted to relicense, sell, or redistribute the project as a
commercial product without written authorization from the project owner.

This package intentionally does **not** contain a `LICENSE` file. Adding an
MIT, Apache, GPL or other licence is a decision for the project owner, not for
a teammate or distributor.

## What recipients may do

Unless the project owner grants broader permission in writing:

- Read, inspect and learn from the source.
- Run the Wokwi simulation and the local dashboard.
- Build and test a physical prototype for personal/team/competition use.
- Make local modifications for your own team, keeping this notice.
- Share the unmodified package with other students/teachers for evaluation.

## What recipients may not do

- Present the project as their own original work.
- Relicense or sell the project or a derived product.
- Remove this notice or the safety disclaimer.
- Publish a public repository or marketplace listing without the owner's
  authorization.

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

## GitHub and public release

The package is structured to be GitHub-ready, but it is **not** authorized for
public release by default. Before creating a public repository or changing an
existing repository's visibility:

1. Obtain explicit authorization from the project owner.
2. Add the chosen `LICENSE` file if the owner authorizes one.
3. Confirm that `secrets.h`, `.env`, keys, certificates and personal data are
   excluded.
4. Review third-party licence obligations.
5. Re-run the distribution validation and secret scan.

## Contact

For licensing or reuse permission, contact the project owner through the
channel by which you received this package. Do not send credentials or
personal data in a licensing request.
