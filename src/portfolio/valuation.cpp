#include "portfolio/valuation.hpp"

#include <cstdint>

namespace portfolio {
namespace {

// Rounds a numerator to a nearest integer divided by a denominator.
int64_t round_to_nearest(int64_t numerator, int64_t denominator) {
  if (denominator == 0) {
    return 0;
  }
  // Rounds to nearest integer.
  if (numerator >= 0) {
    return (numerator + denominator / 2) / denominator;
  }
  return (numerator - denominator / 2) / denominator;
}

}  // namespace

// Calculates total market value of a lot
int64_t calculate_lot_market_value(int64_t lot_shares, int64_t current_price) {
  __int128_t total_market_value = static_cast<__int128_t>(lot_shares) * static_cast<__int128_t>(current_price);
  // Checks for overflow
  if (total_market_value > static_cast<__int128_t>(INT64_MAX)) {
    return INT64_MAX;
  }
  // Checks for underflow
  if (total_market_value < static_cast<__int128_t>(INT64_MIN)) {
    return INT64_MIN;
  }
  return round_to_nearest(static_cast<int64_t>(total_market_value), kPartialShareFactor);
}

// Calculates the valuation of a portfolio using the given quotes.
ValuedPortfolio calculate_portfolio_valuation(const Portfolio& portfolio, const std::unordered_map<std::string, prices::PriceQuote>& quotes_map) {
  ValuedPortfolio valued_portfolio;
  valued_portfolio.holdings.reserve(portfolio.holdings.size());

  // Calculate the valuation for each holding
  for (const auto& holding : portfolio.holdings) {
    ValuedHolding valued_holding;
    valued_holding.id = holding.id;
    valued_holding.ticker = holding.ticker;
    valued_holding.category = holding.category;
    valued_holding.shares = holding.shares;
    valued_holding.target_weight_pct = holding.target_weight_pct;

    // Get the current price for the holding
    auto quote_iterator = quotes_map.find(holding.ticker);
    if (quote_iterator != quotes_map.end()) {
      valued_holding.current_price = quote_iterator->second.price;
    }

    // Calculate the valuation for each lot
    valued_holding.lots.reserve(holding.lots.size());
    for (const auto& lot : holding.lots) {
      ValuedLot valued_lot;
      valued_lot.lot = lot;
      if (valued_holding.current_price.has_value()) {
        valued_lot.current_price = *valued_holding.current_price;
        valued_lot.total_market_value = calculate_lot_market_value(lot.shares, *valued_holding.current_price);
      }
      valued_holding.total_market_value += valued_lot.total_market_value;
      valued_holding.lots.push_back(valued_lot);
    }

    // Add the valued holding to the portfolio
    valued_portfolio.total_market_value += valued_holding.total_market_value;
    valued_portfolio.holdings.push_back(std::move(valued_holding));
  }
  return valued_portfolio;
}

}  // namespace portfolio
