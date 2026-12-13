# Distribution Report — Koshi FloodGuard 2.1

## Package

| Item | Value |
|---|---|
| Package | Koshi FloodGuard 2.1 portable distribution |
| Version | 2.1.0 |
| Creation date | 2026-12-13 |
| Distribution folder | `Koshi-FloodGuard-2.1-Share/` (the folder containing this report) |
| ZIP | Sibling file `Koshi-FloodGuard-2.1-Share.zip` |
| ZIP size / SHA-256 | Recorded in the sibling `Koshi-FloodGuard-2.1-Share.zip.sha256` and the final delivery message. A ZIP cannot contain its own checksum. |
| Distributed files | 33 (30 project files + `FILE_MANIFEST.md` + `DISTRIBUTION_REPORT.md` + `SHA256SUMS.txt`) |
| Wokwi project | https://wokwi.com/projects/483296757987164161 |
| Main firmware | `firmware/koshi_floodguard.ino` |
| Dashboard | `dashboard/index.html` |
| Documentation | `docs/` plus the root guides |
| Licence | No open-source licence authorized; see `LICENSE_STATUS.md` |

## Source consistency

| Check | Result |
|---|---|
| Package firmware vs Wokwi saved firmware | **MATCH** — both SHA-256 `82C348740602E59AAE31EDD7C9FB9670F5C5DAA03916BC2B884EFA8885DBF381` |
| Firmware version | `FW_VERSION "2.1.0"` |
| Wokwi build mode in packaged firmware | `KOSHI_MODE_WOKWI` (physical mode available by one-line switch) |
| Diagram parts / connections / text notes | 34 / 51 / 14 — same as the saved Wokwi circuit |
| Diagram canonical JSON hash | `A44DEEE040039C3FA7CD39490DEFACA6D4F05C5F2850B73F7181B663BA806CEC` for both local and saved Wokwi content (formatting differs only) |
| Required ESP32 pins in diagram | All present (5, 13–19, 21–23, 25–27, 32–35) |
| Libraries | `LiquidCrystal I2C`, `DHT sensor library for ESPx`, `RTClib`, `ESP32Servo`, `PubSubClient` |

## Secret scan

**Result: PASS.** No real credentials, private keys, `.env` files, local
`secrets.h`, browser profiles or authentication cookies are included.

- `firmware/secrets.h.example` contains placeholders only.
- The only certificate marker is the placeholder CA block in the example.
- Scans for private keys, AWS-style keys, and non-placeholder password/token
  assignments returned **0** hits.
- `.gitignore` excludes `secrets.h`, `.env`, keys, certificates and local
  configuration.

## Path portability

**Result: PASS.**

- Scans for Windows user-profile paths, macOS user paths, browser Downloads
  paths and Desktop paths returned **0** hits in the distributed files.
- The dashboard references only `style.css`, `app.js` and
  `vendor/mqtt.min.js` relatively.
- No build cache, temporary directory, browser profile or unrelated personal
  file is included.
- The Wokwi URL is the only external project reference; it is intentional.

## Validation performed

| Check | Result |
|---|---|
| Required file presence | **PASS** — 30 project files present before the report/manifest additions |
| JSON syntax | **PASS** — `wokwi/diagram.json` parses |
| Firmware completeness | **PASS** — 3,292 lines / 119,371 characters; matches Wokwi source hash |
| Dashboard assets | **PASS** — CSS, JS and bundled mqtt.js load from the packaged folder |
| Dashboard DEMO | **PASS** — badge `DEMO MODE · SIMULATED`; 9 health rows |
| Dashboard LIVE | **PASS** — `LIVE · WOKWI ESP32`, MQTT connected, live NORMAL telemetry |
| Dashboard mobile | **PASS** — 500 px viewport, 2-column metrics, no horizontal overflow |
| Console errors | **PASS** — no error/warning console messages on the packaged dashboard |
| Secret scan | **PASS** — 0 real credential hits |
| Absolute-path scan | **PASS** — 0 personal absolute paths |
| ZIP extraction | **PASS** — extracted to a separate temporary directory and re-checked |
| Extracted firmware vs package | **HASH MATCH** |
| Extracted dashboard | **PASS** — opened from the extracted copy, assets and LIVE telemetry verified |
| Compile verification | Firmware is byte-identical to the source compiled and run in Wokwi 2.1. A fresh local ESP32 toolchain compile was not performed because the distribution does not bundle the ESP32 core or Arduino libraries. |

## GitHub-ready status

The folder is structured for a repository:

- Root `README.md`, `.gitignore`, `CHANGELOG.md`, `FILE_MANIFEST.md`,
  `LICENSE_STATUS.md`.
- Clear `firmware/`, `wokwi/`, `dashboard/`, `docs/`, `screenshots/`,
  `examples/` directories.
- Suggested repository name: `koshi-floodguard-2.1`
- Suggested description: “ESP32-based smart flood monitoring and automatic
  road safety prototype featuring dual water-level sensing, real-time alerts,
  MQTT IoT dashboard, and Wokwi simulation.”

The package is **not published** and has **no open-source licence**. Do not
create a public repository or change visibility without the owner's explicit
authorization.

## Known limitations

- Physical hardware was not available; the physical build is compile/boot
  verified, not hardware-tested.
- The DHT read can block the safety loop for ~100 ms.
- Wokwi's Private Gateway is not enabled, so the ESP32 HTTP page is not
  reachable from the host in the demo; MQTT is the verified live path.
- Wokwi's SD tab cannot inspect runtime CSV bytes.
- The public MQTT broker/namespace is a demonstration transport; independent
  teams must use unique namespaces and physical deployments must use TLS.
- Test 17 (startup with both sensors failed) is blocked by RAM-only fault
  flags; the runtime equivalent passes.
- The prototype is not a certified flood-warning or road-safety system.

## Verification statement

The packaged firmware is the same 2.1 source that was saved to the Wokwi
project, compiled and run there. The packaged dashboard was opened from the
distribution folder and from the extracted ZIP; it loaded its local assets,
connected to MQTT, received live telemetry, and passed the mobile/no-overflow
check. The exact ZIP size and SHA-256 are in the sibling `.sha256` file and the
delivery message because a ZIP cannot include its own hash.
