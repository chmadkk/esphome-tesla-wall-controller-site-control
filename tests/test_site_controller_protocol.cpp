#include "site_controller_protocol.h"
#include "site_controller_policy.h"

#include <array>
#include <cassert>
#include <cstdint>

using namespace twc_site_protocol;

template <size_t N> void valid_frame(const std::array<uint8_t, N> &frame) {
  assert(frame[0] == 0x10 && frame[1] == 0x64);
  assert(frame[2] == N - 5);
  const uint16_t crc = crc16(frame.data(), N - 2);
  assert(frame[N - 2] == static_cast<uint8_t>(crc));
  assert(frame[N - 1] == static_cast<uint8_t>(crc >> 8));
}

int main() {
  // CRC vector from Project Helianthus' FC100 worked vitals example;
  // see docs/sources.md for the source and CC0-1.0 documentation license.
  const uint8_t vitals[] = {0x10, 0x64, 0x04, 0x32, 0x02, 0x0a, 0x00};
  assert(crc16(vitals, sizeof(vitals)) == 0xfd5a);

  const auto read = read_limit();
  valid_frame(read);
  assert((read[3] == 0x32 && read[5] == 0xda && read[6] == 0x01));

  for (uint8_t amps = 6; amps <= 16; ++amps) {
    const auto limit = set_limit(amps);
    valid_frame(limit);
    assert((limit[3] == 0x32 && limit[5] == 0xca && limit[6] == 0x01));
    assert((limit[8] == 0x0a && limit[9] == 0x04));
    assert((limit[10] == 0x08 && limit[11] == amps));
    assert((limit[12] == 0x10 && limit[13] == 15));
  }

  const auto start = charge_command(1);
  const auto stop = charge_command(2);
  valid_frame(start);
  valid_frame(stop);
  assert((start[5] == 0xba && start[6] == 0x02 && start[11] == 1));
  assert((stop[5] == 0xba && stop[6] == 0x02 && stop[11] == 2));
  assert(start[12] != stop[12] || start[13] != stop[13]);

  const float budget_a = twc_site_policy::budget(25.0f, 10);
  assert(budget_a == 22.5f);
  assert(twc_site_policy::next_limit(23.0f, budget_a, 16, 16, false) == 15);
  assert(twc_site_policy::next_limit(24.5f, budget_a, 16, 16, false) == 14);
  assert(twc_site_policy::next_limit(19.0f, budget_a, 10, 16, false) == 11);
  assert(twc_site_policy::next_limit(19.0f, budget_a, 10, 16, true) == 6);
  assert(twc_site_policy::next_limit(19.0f, budget_a, 16, 10, false) == 10);
  twc_site_policy::FloorOverloadDebounce debounce;
  assert(!debounce.update(1000u, false, 26.0f, budget_a));
  assert(!debounce.update(2000u, true, 23.1f, budget_a));
  assert(!debounce.update(6999u, true, 23.1f, budget_a));
  assert(debounce.update(7000u, true, 23.1f, budget_a));
  assert(!debounce.update(7001u, true, 22.0f, budget_a));
  assert(!debounce.update(8000u, true, 23.1f, budget_a));
  assert(!debounce.update(10000u, true, 23.1f, budget_a));
  assert(twc_site_policy::sample_fresh(1000u, 1001u));
  assert(twc_site_policy::sample_age_ms(1000u, 1001u) == 0u);
  assert(twc_site_policy::sample_fresh(1200u, 1000u));
  assert(!twc_site_policy::sample_fresh(5000u, 1000u));
  assert(!twc_site_policy::sample_fresh(1000u, 0u));
  assert(twc_site_policy::sample_age_ms(10u, UINT32_MAX - 9u) == 20u);
}
