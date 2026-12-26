# Sources and attribution

This project is distributed under [MIT](../LICENSE). The following sources
informed its protocol handling, hardware setup and integration. Links are to
the original maintainers. Protocol facts and public documentation are credited
here; the project does not bundle upstream documentation or firmware images.

| Area | Source and contribution |
| --- | --- |
| Tesla RS-485 site-controller framing, FC100 dispatch and replies | [Project Helianthus, RS-485 site-controller protocol](https://github.com/Project-Helianthus/helianthus-docs-modbus/blob/main/protocols/tesla/rs485-site-controller-protocol.md). Its [documentation license](https://github.com/Project-Helianthus/helianthus-docs-modbus/blob/main/LICENSE) places public protocol knowledge under CC0-1.0. |
| TEDAPI 6/25 temporary current request, 6/27 readback and 6/39 charge command | [Project Helianthus, TEDAPI specification](https://github.com/Project-Helianthus/helianthus-docs-modbus/blob/main/protocols/tesla/tedapi-specification.md). The firmware version boundaries and provisional statements in that specification matter; successful receipt alone does not establish a physical charging response. |
| Shelly Pro 3EM local current fields and HTTP endpoint | [Shelly, EM component API](https://shelly-api-docs.shelly.cloud/gen2/ComponentsAndServices/EM/), including `EM.GetStatus?id=0` and `a_current`, `b_current`, `c_current`. |
| LilyGO T-CAN485 GPIO mapping | [LILYGO, T-CAN485 pin configuration](https://github.com/Xinyuan-LilyGO/T-CAN485/blob/arduino-esp32-libs_v3.0.1/lib/Mylibrary/pin_config.h). This project uses the pin numbers as hardware facts; it does not include that GPL-3.0 source file. Check the exact board revision before installation. |
| ESPHome Git component packaging and refresh behavior | [ESPHome, External Components](https://esphome.io/components/external_components/). |
| Earlier community work on Gen 3 meter emulation and load limiting | [PVi1/esphome-twc-control](https://github.com/PVi1/esphome-twc-control), MIT licensed. That project helped motivate the earlier meter-emulation experiments. This release uses a different FC100 site-controller interface. |

The installation observations in [README Status](../README.md#status) come from
the project owner's testing on one charger with firmware 26.42. They are
distinct from the linked specifications and are not a general compatibility
claim. The load budget, retry cadence, Shelly staleness threshold and restart
policy in this repository are project design choices; they are not Tesla or
Shelly recommendations.

Tesla, Wall Connector, Shelly, ESPHome and LILYGO are names of their respective
owners. This is a community project and is not affiliated with or endorsed by
those owners.
