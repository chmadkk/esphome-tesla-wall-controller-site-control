# Changelog

## Unreleased

- Prepared a portable ESPHome configuration for LilyGO T-CAN485.
- Added direct Shelly Pro 3EM polling and automatic per-phase load control.
- Added FC100 current-limit readback and manual charge start/stop buttons.
- Added a read attempt after ESP restart to recover an existing FC100 session.
- Added host-side tests for FC100 frames and load-control decisions.
- Validated the ESPHome configuration and compiled the packaged ESP32 firmware
  with ESPHome 2026.12.2 and non-production example credentials.

The FC100 start/stop path and reconnect-after-OTA path still need an on-device
charging test before the first stable release.
