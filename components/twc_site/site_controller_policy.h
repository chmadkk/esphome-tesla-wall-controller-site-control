#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace twc_site_policy {

inline uint32_t sample_age_ms(uint32_t now, uint32_t sample) {
  if (sample == 0) return UINT32_MAX;
  // The Shelly task may publish a new timestamp after the control task took
  // its 'now' snapshot. Treat this small cross-task skew as age zero.
  if (sample > now && sample - now <= 1000u) return 0;
  return now - sample;  // Also works across the uint32_t timer wrap.
}

inline bool sample_fresh(uint32_t now, uint32_t sample) {
  return sample_age_ms(now, sample) < 4000u;
}

inline float budget(float main_limit_a, int reserve_percent) {
  return main_limit_a * (1.0f - reserve_percent / 100.0f);
}

inline bool no_room_at_six(float worst_a, float budget_a, int requested_a) {
  return requested_a >= 6 &&
         worst_a - budget_a > static_cast<float>(requested_a - 6) + 0.5f;
}

inline int next_limit(float worst_a, float budget_a, int requested_a,
                      int max_a, bool hold_at_six) {
  max_a = std::clamp(max_a, 6, 16);
  int next = requested_a < 6 ? 6 : std::min(requested_a, max_a);
  const float excess = worst_a - budget_a;
  if (hold_at_six) next = 6;
  else if (requested_a >= 6 && excess > 0.3f)
    next -= std::max(1, static_cast<int>(std::ceil(excess)));
  else if (requested_a >= 6 && excess < -1.5f)
    next += 1;
  return std::clamp(next, 6, max_a);
}

}  // namespace twc_site_policy
