#pragma once

// Protocol facts: Project Helianthus RS-485 site-controller and TEDAPI specs.
// Attribution and source links: docs/sources.md in this repository.

#include <array>
#include <cstddef>
#include <cstdint>

// Small, platform-independent FC100 encoder. The transport is Modbus RTU;
// the payload is a TEDAPI protobuf envelope for Wall Connector family 6.
namespace twc_site_protocol {

inline uint16_t crc16(const uint8_t *data, size_t count) {
  uint16_t crc = 0xffff;
  for (size_t i = 0; i < count; ++i) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; ++bit)
      crc = (crc & 1) ? (crc >> 1) ^ 0xa001 : crc >> 1;
  }
  return crc;
}

template <size_t N> inline void finish_crc(std::array<uint8_t, N> &frame) {
  const uint16_t crc = crc16(frame.data(), N - 2);
  frame[N - 2] = static_cast<uint8_t>(crc);
  frame[N - 1] = static_cast<uint8_t>(crc >> 8);
}

inline std::array<uint8_t, 10> read_limit() {
  // 6/27 GetProvisionalOperationalParamsRequest.
  std::array<uint8_t, 10> frame = {0x10, 0x64, 0x05, 0x32, 0x03,
                                    0xda, 0x01, 0x00, 0, 0};
  finish_crc(frame);
  return frame;
}

inline std::array<uint8_t, 16> set_limit(uint8_t amps) {
  // 6/25 SetProvisionalOperationalParamsRequest, 15-second lifetime.
  // The omitted inhibitCharging field has protobuf's false default.
  std::array<uint8_t, 16> frame = {0x10, 0x64, 0x0b, 0x32, 0x09, 0xca,
                                    0x01, 0x06, 0x0a, 0x04, 0x08, amps,
                                    0x10, 0x0f, 0, 0};
  finish_crc(frame);
  return frame;
}

inline std::array<uint8_t, 14> charge_command(uint8_t command) {
  // 6/39 PushChargeCommandRequest: 1=start, 2=stop.
  std::array<uint8_t, 14> frame = {0x10, 0x64, 0x09, 0x32, 0x07,
                                    0xba, 0x02, 0x04, 0x0a, 0x02,
                                    0x08, command, 0, 0};
  finish_crc(frame);
  return frame;
}

}  // namespace twc_site_protocol
