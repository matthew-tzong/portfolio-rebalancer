#pragma once

#include "portfolio/holding.hpp"
#include "prices/price_provider.hpp"
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace portfolio {

// Single purchased lot with its market value and price.
struct ValuedLot {
  Lot lot;
  int64_t current_price{0};
  int64_t total_market_value{0};
};

// All lots of a single asset with its market value and price.
struct ValuedHolding {
  int64_t id{0};
  std::string ticker;
  std::string category;
  int64_t shares{0};
  int64_t target_weight_pct{0};
  std::optional<int64_t> current_price;
  std::vector<ValuedLot> lots;
  int64_t total_market_value{0};
};

// All holdings in a portfolio with its total market value.
struct ValuedPortfolio {
  std::vector<ValuedHolding> holdings;
  int64_t total_market_value{0};
};

// Calculates the valuation of a portfolio using the given quotes.
ValuedPortfolio calculate_portfolio_valuation(const Portfolio& portfolio, const std::unordered_map<std::string, prices::PriceQuote>& quotes_map);

// Calculates total market value of a lot
int64_t calculate_lot_market_value(int64_t lot_shares, int64_t current_price);

}  // namespace portfolio
