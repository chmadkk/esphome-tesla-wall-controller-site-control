# Hardware validation checklist

Status of v0.1.1: FC100 limit writes/readback and direct Shelly readings have been observed on one installation. The installation owner reports that FC100 reconnects after ESP OTA and manual start/stop appears to work. The false Shelly-age stop found during a live oven test is fixed in source and regression-tested. FC100 request pacing and the five-second stop debounce are also new. These changes still need an on-device retest. A recorded test of physical charging response, automatic stop/start and recovery on the packaged code remains open.

## Before enabling automatic control

1. Confirm the charger installation maximum and the main fuse rating independently. Check the Shelly CT position and the three phase readings against a known load.
2. With the control switch off, watch `TWC Site Shelly Available`, `Data Age` and `HTTP Status`. Expect available, below 4 s, and HTTP 200.
3. Watch `TWC Site Control State`, `Read Replies`, `Read Timeouts`, `Last Timeout Operation` and `CRC Errors`. The timeout counter covers all FC100 requests; the last operation is 1=read, 2=limit, 3=stop, 4=start. A read reply counter that increases with a plausible `Readback Current` confirms the serial data path. State 4 means the ESP is trying to recover an already active session after its own reboot.
4. Confirm the Wall Connector's own status and vehicle current through an independent observation, such as the charger integration or its own app.

## Controlled charging test

1. With the car charging and a person present, enable `TWC Site Control Enable`. Set Maximum Current to a value below the charger installation maximum. Confirm `Requested Current`, `Readback Current`, and measured vehicle current agree after the charger's response delay.
2. Reduce the maximum by a few amperes. Confirm vehicle current falls. Increase it again and confirm that the limit rises by at most 1 A per roughly five seconds.
3. Press `TWC Site Stop Charging`. Confirm a `Stop Replies` increment, then separately confirm vehicle current falls and the contactor opens. The reply alone is not physical proof.
4. Press `TWC Site Start Charging`. Confirm the fresh Shelly readings and 6 A readback, then a `Start Replies` increment and a measured return to charging. The program waits for 6.5 A of room before starting.
5. Repeat with a controlled household load change. Verify the highest measured mains phase remains compatible with the budget and record the time from the load change to the charging response.
6. While idle or under supervision, OTA the ESP. Confirm FC100 `Read Replies` resume without restarting the charger. If they do not, leave the control switch off and collect the diagnostics.

Do not simulate a Shelly outage by unplugging protective equipment. A software-only test can block the Shelly endpoint under supervision, then confirm a 6/39 stop and recovery after restoring access.

## Release evidence

Record the ESPHome version, Wall Connector firmware, LilyGO revision, Shelly model/firmware, charger installation maximum, mains fuse rating and response measurements. Mark results as observed, unobserved, or failed. Do not label the controller stable solely because FC100 acknowledges a command.
