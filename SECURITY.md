# Security and operational limits

This firmware controls EV charging and must be treated as an experimental
controller until it has been validated on the exact charger and installation.
The main fuse, circuit protection, charger installation limit, and other
electrical protections must be correctly installed independently of this
software. An ESP or RS-485 failure can let the temporary 15-second current
limit expire, after which the Wall Connector may return to its configured
installation limit.

Keep `secrets.yaml` private. Use Home Assistant API encryption and a private
network for the ESP, Shelly and Wall Connector. The Shelly endpoint used here
is plain HTTP on the local network.

Please report security issues privately to the repository maintainer through
GitHub's **Report a vulnerability** feature once the repository is published.
Do not post credentials, private IP addresses or device identifiers in issues.
