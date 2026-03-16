#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace portfolio {


inline constexpr int64_t kPartialShareFactor = 1'000'000;  // micro-shares

// Grouped assets by purchase date
struct Lot {
  int64_t id{0};
  int64_t holding_id{0};
  int64_t shares{0};
  int64_t cost_basis{0};
  std::string acquisition_date;
};

// Owned assets
struct Holding {
  int64_t id{0};
  std::string ticker;
  std::string category;
  int64_t shares{0};
  int64_t target_weight_pct{0};
  std::vector<Lot> lots;
};

// Collection of owned assets
struct Portfolio {
  std::vector<Holding> holdings;
};

} // namespace portfolio
