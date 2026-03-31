#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace prices {

// All currencies are scaled by 10000 to preserve precision.
inline constexpr int64_t kScaledUSD = 10000;

// A price quote for a single ticker, defaulting to 0.
struct PriceQuote {
  int64_t price{0};
};

// Abstract base class for price providers.
class PriceProvider {
public:
  virtual ~PriceProvider() = default;

  // Returns a map of ticker to price quote for the given tickers.
  virtual std::unordered_map<std::string, PriceQuote> get_quotes(const std::vector<std::string>& tickers) = 0;
};

}  // namespace prices

