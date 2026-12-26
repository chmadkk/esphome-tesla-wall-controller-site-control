# Releasing

This repository distributes source files. Do not publish a precompiled firmware
image containing installation-specific credentials.

Before a stable release:

1. Complete [hardware validation](validation.md), including 6/39 stop/start,
   physical charging response, Shelly outage behavior and ESP-OTA recovery.
2. Run `make test` and the ESPHome configuration and compile checks. Confirm
   the GitHub Actions build passes on the release commit.
3. Check `git ls-files` for secrets, private IPs, MAC addresses, serial numbers
   and backup configurations. The `.gitignore` is an allowlist, but review it.
4. Update `CHANGELOG.md` with the tested hardware and firmware versions.
5. Tag the reviewed commit and create a GitHub Release from that tag. Mark a
   release candidate as a prerelease; use a stable version only after the
   hardware tests pass.

Users copy the YAML and fill in their own `secrets.yaml` locally. ESPHome
downloads the three headers from the `twc_site` external component in GitHub.
