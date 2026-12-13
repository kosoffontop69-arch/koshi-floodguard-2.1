# File Manifest — Koshi FloodGuard 2.1

Package version: **2.1.0** · Generated: **2026-12-13**

This manifest lists every distributed file except itself and `SHA256SUMS.txt`
(a manifest cannot contain its own checksum). The final ZIP checksum is in
the sibling `Koshi-FloodGuard-2.1-Share.zip.sha256` because a ZIP cannot
contain its own hash.

| File | Purpose | Required? | Version / dependency | SHA-256 |
|---|---|---|---|---|
| `.gitignore` | Git ignore rules (secrets, caches) | Yes for Git use | 2.1.0 | `911D0359A9D7A4B8E012A352E42F8D3133A59B32941C1AB5F8C41A86374CA1E6` |
| `CHANGELOG.md` | Version history | Optional | 2.1.0 | `F7A3AFAA8311FAC013A8BF6D69FA24EC52A53C68FD7BA8C29DC75FD7E8075C3C` |
| `dashboard/app.js` | Dashboard DEMO/LIVE logic | Yes for dashboard | 2.1.0 | `57FA396ECD31DE816F5A46FD7416FA1FDF103FCC800C744D3F96830003EA1AEF` |
| `dashboard/index.html` | Dashboard page | Yes for dashboard | 2.1.0 | `AA1C5E7EB5D145225451026555957B873BE458862F67D4CD6C46D63DC0B42BEA` |
| `dashboard/style.css` | Dashboard styling | Yes for dashboard | 2.1.0 | `E2BA657594D92701EC949E669DBA5E5FB96C3D1F2DBC682A944F00085F203239` |
| `dashboard/vendor/mqtt.min.js` | Bundled mqtt.js over WebSocket | Yes for LIVE MQTT | mqtt.js v5.10.1 | `B088A7F9045DF4E478DBC378F41125066E43D9C602755EE4C5CDA0F3E9380BA0` |
| `DISTRIBUTION_REPORT.md` | Packaging and validation report | Optional | 2.1.0 | `47C2258379DE16F9975EF2FF7C7FEA27997B2C4CCF2FA364C9B01019054897F3` |
| `docs/ARCHITECTURE.md` | Documentation: ARCHITECTURE | Optional | 2.1.0 | `170AD5FE28BF16FF2EA782EC56C58EA06856B2401168EA0ECE2197EBD81F04D8` |
| `docs/AUDIT_V2_1.md` | Documentation: AUDIT V2 1 | Optional | 2.1.0 | `21833FDF4194774B75FACFCCD91181DB9E9C9A6BE0929940569876EA32A1C750` |
| `docs/HARDWARE_IMPLEMENTATION.md` | Documentation: HARDWARE IMPLEMENTATION | Optional | 2.1.0 | `47B33158BA8A67C019C48AD8CAEDC4ECD2269C7B252FD98F01008C06893729E5` |
| `docs/SENSOR_CALIBRATION.md` | Documentation: SENSOR CALIBRATION | Optional | 2.1.0 | `9A7125819C705D0CF271A6703B08AED9BD61A74C2E4B12A32F436B39E12CCB1E` |
| `docs/TESTING.md` | Documentation: TESTING | Optional | 2.1.0 | `32DFF4412D431E99702DBE530F7F6BD223CAC261A3D8798C99B572D5F1489223` |
| `docs/WIRING.md` | Documentation: WIRING | Optional | 2.1.0 | `3A859329E3DAE4AC272E46DBF84D41138328FCC69ED5D0016A4461233A7D625F` |
| `examples/physical-configuration.md` | Sanitized configuration example | Optional | 2.1.0 | `CC7225A5D92FF1EEB27F3202BC486F4AC5C4C2FD3E5A705690B1EAA68AB73822` |
| `examples/README.md` | Sanitized configuration example | Optional | 2.1.0 | `BEC44F492D7E0DAD8E456B029C0BC9FDB203654AFD9993E776C2E103D6D62FA7` |
| `examples/topic-namespaces.md` | Sanitized configuration example | Optional | 2.1.0 | `0987D15E0CF00C4840B02F474A3D656923C8D0F82AE7E2E96126BF52995848BD` |
| `firmware/koshi_floodguard.ino` | Complete ESP32 firmware | Yes | 2.1.0 | `82C348740602E59AAE31EDD7C9FB9670F5C5DAA03916BC2B884EFA8885DBF381` |
| `firmware/secrets.h.example` | Physical deployment credential template (placeholders) | Yes for physical | 2.1.0 | `6688BECCB1AAEBE1D15BF663CF6483ABD705EB624C7D8D2390D787FBC256E120` |
| `LICENSE_STATUS.md` | Licensing status and third-party notes | Optional | 2.1.0 | `CDE1D7A07F8224288BBB12EC2840C5B844BA2F9DF23115E7CFBC26DEF1A8BDBB` |
| `QUICK_START.md` | Seven-step guide for a new user | Yes (recommended) | 2.1.0 | `583456BE0A5FF209B5ABBC9D45FE79E22E47EDDFB95D5CB66E3189427CFC39D9` |
| `README.md` | Main distribution guide | Yes | 2.1.0 | `3DB67601B1D6F305B0E90F14E78468328E343FC3424B8B7F0AFE344D41EB8063` |
| `screenshots/dashboard-desktop.png` | Evidence screenshot | Optional | 2.1.0 | `A42758310F0B244882CCA18C54DE583F4BE61C0272E534E4C457078DBD3FF932` |
| `screenshots/dashboard-mobile.png` | Evidence screenshot | Optional | 2.1.0 | `77E82C8787187591272AA5DAC4371A4D6010D2C4D36E69C1FD57EA550295BC16` |
| `screenshots/wokwi-critical.png` | Evidence screenshot | Optional | 2.1.0 | `15C7E3D1BD017D0AEB199F51DF64FE23DA4FC8DAA5D94F1602FD61ED3387EA66` |
| `screenshots/wokwi-danger.png` | Evidence screenshot | Optional | 2.1.0 | `E56D52F0392487A80B6E35DA7E7DF1EF725516A585AA4C8AC929B2C53FF58206` |
| `screenshots/wokwi-normal.png` | Evidence screenshot | Optional | 2.1.0 | `CC90D9FDEEAB4B927FD604749955F2C418D565B4C460087305B6941C75990FE3` |
| `screenshots/wokwi-warning.png` | Evidence screenshot | Optional | 2.1.0 | `8677DBF392CD87A311DB42DACEF9BD44451654173BF654F749A1138CE47C3882` |
| `TEAMMATE_SETUP.md` | Teammate/developer setup and contribution guide | Optional | 2.1.0 | `7078FF70D9B016D75ABA082D2CF7CB2305C3C5EDECAD7452FD72707283D27878` |
| `V2_1_RELEASE_REPORT.md` | 2.1 release report | Optional | 2.1.0 | `459B5D24F0DA8E44F726C5A3A5AD0F487E94F66C28E4B7590974304083856475` |
| `wokwi/diagram.json` | Wokwi circuit (34 parts, 51 connections) | Yes for Wokwi | 2.1.0 | `692DAEA124A80F7C09B1C5CB832AD5F01C4FEC517F8D575B46EBA0D0D5118A9B` |
| `wokwi/libraries.txt` | Wokwi Library Manager names | Yes for Wokwi | 2.1.0 | `A52A638079166BF29CB1B49915EE24D39C9BAC352F908A3D5DC22B966C1FB8B6` |

**Files listed:** 31  
**Uncompressed size:** 2493385 bytes (2.38 MiB)

## Notes

- `firmware/koshi_floodguard.ino` is byte-identical to the source compiled
  and saved in the Wokwi project (SHA-256 match).
- `firmware/secrets.h.example` contains placeholders only. No real
  credentials are distributed. `secrets.h` is git-ignored.
- `wokwi/diagram.json` is the pretty-printed local copy; its canonical JSON
  content matches the saved Wokwi circuit (formatting differs only).
- `dashboard/vendor/mqtt.min.js` is bundled so the dashboard works offline;
  LIVE mode still needs network access to the broker.
- Screenshots are optional evidence and can be removed without affecting
  the simulation or dashboard.
