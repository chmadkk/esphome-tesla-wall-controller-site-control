# Contributing

1. Open an issue describing the charger firmware, hardware variant and the
   observed behaviour. Redact network details and device identifiers.
2. Keep protocol changes separate from control-policy changes when possible.
3. Run `make test` and validate the ESPHome configuration before submitting a
   pull request. Describe any on-device test and its measured result.

Protocol behaviour varies by Wall Connector firmware. Label assumptions and
distinguish a decoded reply from a confirmed charging response.
