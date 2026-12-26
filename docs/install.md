# Installation

## Prepare the installation

Confirm the main fuse rating, the charger's installed output limit, the RS-485 pinout on the exact LilyGO board revision, and that the Shelly phase currents include EV charging. An electrician should verify the mains CT placement and the charging circuit.

The firmware targets an ESP32-based LilyGO T-CAN485. Its current pin assignment is GPIO22 TX, GPIO21 RX, GPIO16 RS-485 5 V enable, GPIO19 transceiver enable and GPIO17 automatic direction. Do not copy this pinout to a different board without checking its schematic. Serial settings are 115200 baud, 8N1.

## ESPHome files

Put `twc-site-controller-control.yaml` in the ESPHome configuration directory. The `external_components` entry downloads `components/twc_site` from GitHub during validation and compilation. That component contains the three C++ headers; no manual header copies are needed. The ESPHome builder needs access to GitHub. `refresh: 0s` checks for new commits on every validation, including the dashboard's automatic checks.

Copy `secrets.example.yaml` to `secrets.yaml` in that directory. Fill in the Wi-Fi, API and OTA credentials, the Shelly IP or hostname and the main fuse rating. The Shelly endpoint must answer `EM.GetStatus?id=0` with `a_current`, `b_current` and `c_current` in amperes. Check that the values rise when a known load is turned on.

The YAML defaults to ESPHome node name `twc-site-controller`. For an OTA update of an existing node, change `device_name` to that node's current name before compiling. Change the friendly name if desired. Set the Home Assistant `TWC Site Maximum Current` to the lower of the charger installation limit and circuit rating; the shipped ceiling is 16 A.

Validate the configuration and compile it in ESPHome. Install over USB for the first flash or OTA for an existing node. Do not create two active YAML devices with the same `device_name`.

## Commissioning

Follow [validation.md](validation.md) with the automatic control switch off at first. `TWC Site Shelly Available` should turn on and its data age should remain below four seconds. The FC100 `Read Replies` counter must grow and `Readback Current` must be plausible. A `PASS` token is useful but a valid read reply is stronger evidence that FC100 works.

The ESP now attempts a read of an already active FC100 session after OTA. If the charger has not entered routed mode, it still accepts the `TESLA`/`PASS` startup exchange. If neither produces read replies, inspect the cable and serial diagnostics before rebooting the charger.

## Rollback

Record the Git commit used for a working build. For a repeatable build, replace `@main` in the YAML with a reviewed release tag and change `refresh: 0s` to `refresh: never`. Keep the prior YAML and firmware image for rollback. Install the prior version through the same ESPHome node name. A prior 6/39 stop may still need an explicit start after rollback; confirm the charger's state before leaving the installation unattended. Do not rely on an expired 6/25 limit as an overload safeguard.
