# Changelog

## v0.1.1

- Fixed a cross-task timestamp race that could make a fresh Shelly reading
  appear roughly 4.3 million seconds old and trigger a false charge stop.
- Applied the same timestamp handling to the Shelly availability and data-age
  diagnostics, with regression tests for task timing and timer wraparound.
- Reduced unnecessary FC100 refreshes while the requested limit is unchanged.
  A new Shelly sample still prompts a limit change quickly when mains load rises.
- Added a five-second overload debounce after a 6 A limit is confirmed before
  automatic stop, plus a diagnostic for which FC100 operation last timed out.

## v0.1.0

- Packaged the controller headers as a Git-backed ESPHome external component;
  new builds check the repository for updates without manual header copies.
- Prepared a portable ESPHome configuration for LilyGO T-CAN485.
- Added direct Shelly Pro 3EM polling and automatic per-phase load control.
- Added FC100 current-limit readback and manual charge start/stop buttons.
- Added a read attempt after ESP restart to recover an existing FC100 session.
- Added host-side tests for FC100 frames and load-control decisions.
- Validated the ESPHome configuration and compiled the packaged ESP32 firmware
  with ESPHome 2026.12.2 and non-production example credentials.

The installation owner reports successful FC100 reconnection after ESP OTA
and apparently working manual start/stop. The packaged release still needs a
recorded physical charging and automatic stop/start test.
