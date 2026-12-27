# ESPHome Tesla Wall Connector Site Control

Direct Shelly Pro 3EM load control for a Tesla Wall Connector Gen 3 using a LilyGO T-CAN485 and Modbus function 100 (TEDAPI). **Hardware validation remains open for automatic stop/restart and recovery after ESP OTA on the packaged release.**

> This is experimental EV charging control. Keep the charger installation limit and circuit protection configured correctly. A temporary current limit expires after 15 seconds if communication stops.

## What it does

- Reads all three mains phase currents directly from a Shelly Pro 3EM over local HTTP, without routing measurements through Home Assistant.
- Calculates a per-phase budget from the main fuse rating and a configurable reserve (default 10%).
- Sends a temporary 6–16 A charging limit with TEDAPI 6/25 over RS-485 FC100, then reads it back with 6/27.
- Reduces the limit promptly when load exceeds the budget. It raises the limit in 1 A steps, around five seconds apart.
- Waits for five seconds of sustained overload after confirming a 6 A limit before an automatic load-related stop. Manual stop and loss of Shelly data retain their separate behavior.
- Uses TEDAPI 6/39 to request stop when Shelly data is stale or 6 A cannot fit within the budget. Separate Home Assistant buttons request stop and safe restart.
- Attempts a read after an ESP reboot so an already active RS-485 session can be recovered without rebooting the Wall Connector.

The Wall Connector pulls data from the RS-485 bus in its meter mode, but this project uses the **site-controller protocol**. The ESP sends FC100 requests to the charger at address 16; the charger is the responder. The charger’s normal installation current limit remains in place.

## Status

| Feature | Evidence |
| --- | --- |
| FC100 connection and 6/25 limit with 6/27 readback | Observed on one Gen 3 charger with firmware 26.42; a lower requested current was followed by an immediate charging reduction. |
| Direct Shelly current readings | Observed on the ESP with HTTP 200 and all three phase values. |
| Automatic load regulation | Implemented and covered by host-side policy tests; the packaged version still needs a controlled charging test. |
| 6/39 start/stop and reconnect after ESP OTA | The installation owner reports that the RS-485 connection survives ESP OTA and that manual start/stop appears to work. A recorded response test on the packaged release is still pending. |

The packaged YAML was validated and its ESP32 firmware compiled successfully
with ESPHome 2026.12.2 using example credentials. This checks the build, not
the charging response on hardware.

See [validation steps](docs/validation.md) before calling a deployment production ready.

## Requirements

- Tesla Wall Connector Gen 3 with external RS-485 connected as a site controller. The project was developed against charger firmware 26.42.
- LilyGO T-CAN485 with an ESP32, powered and wired for RS-485. GPIO 22 TX, GPIO 21 RX, GPIO 16 5 V enable, GPIO 19 transceiver enable and GPIO 17 automatic direction are currently fixed in the firmware.
- Shelly Pro 3EM with phase-current measurements **including the charger**, reachable by local HTTP at `/rpc/EM.GetStatus?id=0`.
- ESPHome 2026.9.0 or newer, Home Assistant for configuration and diagnostics, and a correctly configured charger installation current limit.

## Install

1. Copy `twc-site-controller-control.yaml` into the ESPHome configuration directory. ESPHome fetches the matching controller headers from this GitHub repository on every configuration validation/build.
2. Copy `secrets.example.yaml` to `secrets.yaml` there and replace every example value. Set `shelly_ip` and `main_breaker_limit_a` for your installation.
3. In the YAML, set `device_name` to your existing ESPHome node name if updating an installed controller. Set the charger’s actual installation maximum in the `TWC Site Maximum Current` number; the default and YAML ceiling are 16 A.
4. Validate and compile the YAML in ESPHome. Install it over USB or OTA. The control switch starts off on a new installation.
5. Follow the [commissioning checklist](docs/validation.md). Enable automatic control only after the RS-485 read replies and Shelly age look healthy.

An expanded [installation guide](docs/install.md) covers wiring assumptions, setup, rollback and troubleshooting. [Dansk vejledning](docs/da.md).

The YAML tracks `main` with `refresh: 0s`, so future builds can pick up new controller code without copying `.h` files. This is a source update at build time, not an automatic update of a running ESP. For a repeatable firmware build, change the Git reference from `@main` to a reviewed release tag and use `refresh: never`.

## Home Assistant controls

| Entity | Action |
| --- | --- |
| TWC Site Control Enable | Enables automatic load control. It remembers its state across ESP restarts. |
| TWC Site Maximum Current | User ceiling, 6–16 A. Must not exceed the installed charger and circuit rating. |
| TWC Site Reserve | Mains reserve, 0–30%; default 10%. |
| TWC Site Stop Charging | Requests a 6/39 stop and holds the manual stop until Start is pressed. |
| TWC Site Start Charging | Enables control, requires fresh Shelly readings and 6.5 A of room, confirms a 6 A limit, then requests 6/39 start. |

Diagnostics include Shelly availability and age, HTTP status, current per phase, FC100 replies, timeouts, requested limit, readback limit and stop/start reply counts. A 6/39 reply only confirms receipt; check the vehicle or contactor to verify physical charging.

`Readback Current` is the provisional limit reported by TEDAPI 6/27, not the current the car actually draws. After the 15-second provisional limit expires, it may show 32 A; this is not evidence that the car is drawing 32 A or that the installation permits it. The timeout counter covers all FC100 requests. `Last Timeout Operation` identifies the latest timed-out command: 1=read, 2=limit, 3=stop, 4=start.

For load control the ESP uses the highest Shelly phase current. It subtracts any amount above the configured mains budget from the requested charging limit, down to 6 A, and checks the next Shelly readings before changing it again. The readback is a limit, so subtracting it from the mains measurement would misstate the other loads while the vehicle ramps or is stopped. Set `TWC Site Reserve` to 0% for a 25 A budget with a 25 A `main_breaker_limit_a`; 5% reserve makes the budget 23.75 A.

## Important limits

- The Shelly must measure the same three mains phases as the charger. A wrong CT location or phase mapping makes the budget calculation wrong.
- Wi-Fi/HTTP and the RS-485 link have latency. The program cannot prevent every short overload.
- The temporary limit expires if the ESP or serial link stops. The charger can return to its configured installation limit.
- A stop command may remain active after an ESP restart. Use the Start button if charging does not resume; the controller cannot infer an earlier stop solely from a new FC100 session.
- Charger Vitals are not required for control and missing Vitals do not themselves stop charging.

The protocol implementation is based on the community [RS-485 site-controller specification](https://github.com/Project-Helianthus/helianthus-docs-modbus/blob/main/protocols/tesla/rs485-site-controller-protocol.md) and [TEDAPI message specification](https://github.com/Project-Helianthus/helianthus-docs-modbus/blob/main/protocols/tesla/tedapi-specification.md). Behaviour may differ on other firmware versions. See [Sources and attribution](docs/sources.md) for the origins and licenses of the protocol, Shelly fields, LilyGO pin mapping and related community work.

## Development

Run `make test` for platform-independent FC100 frame and control-policy tests. ESPHome configuration validation and firmware compilation are separate checks. The public package intentionally excludes local secrets, meter-emulation experiments and installation backups.

MIT licensed. See [Contributing](CONTRIBUTING.md), [Security](SECURITY.md) and [Changelog](CHANGELOG.md).
