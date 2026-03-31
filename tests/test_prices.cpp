#include "portfolio/valuation.hpp"
#include "prices/yahoo_price_provider.hpp"

#include <cassert>
#include <iostream>
#include <unordered_map>

using namespace portfolio;
using namespace prices;

// Tests extracting price from JSON success
static void test_extract_price_from_json_success() {
  const std::string json = R"({
    "chart": {
      "result": [{
        "meta": { "regularMarketPrice": 123.4567 }
      }],
      "error": null
    }
  })";

  auto price = extract_price_from_json(json);
  assert(price.has_value());
  assert(*price == 1234567);
  std::cout << "test_extract_price_from_json_success: PASS\n";
}

// Tests extracting price from JSON with missing fields
static void test_extract_price_from_json_with_missing_fields() {
  const std::string json_missing = R"({"chart":{"result":[{"meta":{}}]}})";
  assert(!extract_price_from_json(json_missing).has_value());

  const std::string json_empty_result = R"({"chart":{"result":[]}})";
  assert(!extract_price_from_json(json_empty_result).has_value());

  const std::string json_no_chart = R"({"foo":123})";
  assert(!extract_price_from_json(json_no_chart).has_value());

  std::cout << "test_extract_price_from_json_with_missing_fields: PASS\n";
}

// Tests extracting price from JSON with invalid JSON
static void test_extract_price_from_invalid_json() {
  const std::string bad = R"({ "chart": )";
  assert(!extract_price_from_json(bad).has_value());
  std::cout << "test_extract_price_from_invalid_json: PASS\n";
}

// Tests calculating lot market value
static void test_calculate_lot_market_value() {
  int64_t shares = (1 * kPartialShareFactor) + (kPartialShareFactor / 2);
  int64_t current_price = 10 * kScaledUSD;
  assert(calculate_lot_market_value(shares, current_price) == 15 * kScaledUSD);
  std::cout << "test_calculate_lot_market_value: PASS\n";
}

// Tests calculating portfolio valuation
static void test_calculate_portfolio_valuation() {
  Portfolio portfolio;
  Holding holding;
  holding.id = 1;
  holding.ticker = "VOO";
  holding.category = "US Equity";
  holding.shares = 2 * kPartialShareFactor;
  holding.target_weight_pct = 5000;
  holding.lots.push_back(Lot{1, 1, 2 * kPartialShareFactor, 0, "2024-01-01"});
  portfolio.holdings.push_back(holding);
  std::unordered_map<std::string, PriceQuote> quotes_map;
  quotes_map["VOO"] = PriceQuote{100 * kScaledUSD};

  auto portfolio_valuation = calculate_portfolio_valuation(portfolio, quotes_map);
  assert(portfolio_valuation.holdings.size() == 1);
  assert(portfolio_valuation.total_market_value == 200 * kScaledUSD);
  assert(portfolio_valuation.holdings[0].current_price.has_value());
  assert(*portfolio_valuation.holdings[0].current_price == 100 * kScaledUSD);
  assert(portfolio_valuation.holdings[0].lots.size() == 1);
  assert(portfolio_valuation.holdings[0].lots[0].total_market_value == 200 * kScaledUSD);
  std::cout << "test_calculate_portfolio_valuation: PASS\n";
}

void test_prices_all() {
  test_extract_price_from_json_success();
  test_extract_price_from_json_with_missing_fields();
  test_extract_price_from_invalid_json();
  test_calculate_lot_market_value();
  test_calculate_portfolio_valuation();
  std::cout << "Prices tests: PASS\n";
}
