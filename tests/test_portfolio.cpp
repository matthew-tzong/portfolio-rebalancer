#include "portfolio/holding.hpp"
#include <cassert>
#include <iostream>

using namespace portfolio;

// Tests the fields of a lot
static void test_lot_fields() {
  Lot a{1, 10, 100, 5000000, "2026-03-10"};  // cost_basis 500.00
  assert(a.id == 1);
  assert(a.holding_id == 10);
  assert(a.shares == 100);
  assert(a.cost_basis == 5000000);
  assert(a.acquisition_date == "2026-03-10");
  std::cout << "test_lot_fields: PASS\n";
}

// Tests the fields of a holding and its lots
static void test_holding_fields_and_lots() {
  Holding h1;
  h1.id = 1;
  h1.ticker = "VOO";
  h1.category = "US Equity";
  h1.shares = 150 * kPartialShareFactor;
  h1.target_weight_pct = 2500;  // 25%
  h1.lots.push_back(Lot{1, 1, 100 * kPartialShareFactor, 4000000, "2026-03-10"});
  h1.lots.push_back(Lot{2, 1, 50 * kPartialShareFactor, 2100000, "2026-03-11"});

  assert(h1.id == 1);
  assert(h1.ticker == "VOO");
  assert(h1.category == "US Equity");
  assert(h1.shares == 150 * kPartialShareFactor);
  assert(h1.target_weight_pct == 2500);
  assert(h1.lots.size() == 2);
  assert(h1.lots[0].id == 1);
  assert(h1.lots[0].holding_id == 1);
  assert(h1.lots[0].shares == 100 * kPartialShareFactor);
  assert(h1.lots[0].cost_basis == 4000000);
  assert(h1.lots[0].acquisition_date == "2026-03-10");
  assert(h1.lots[1].id == 2);
  assert(h1.lots[1].holding_id == 1);
  assert(h1.lots[1].shares == 50 * kPartialShareFactor);
  assert(h1.lots[1].cost_basis == 2100000);
  assert(h1.lots[1].acquisition_date == "2026-03-11");
  std::cout << "test_holding_fields_and_lots: PASS\n";
}

// Tests the fields of a portfolio
static void test_portfolio_fields() {
  Portfolio p1;
  p1.holdings.push_back(Holding{1, "VOO", "US Equity", 100 * kPartialShareFactor, 2500, {}});
  assert(p1.holdings.size() == 1);
  assert(p1.holdings[0].ticker == "VOO");
  assert(p1.holdings[0].shares == 100 * kPartialShareFactor);
  std::cout << "test_portfolio_fields: PASS\n";
}

// Tests a portfolio is identified as empty
static void test_empty_portfolio() {
  Portfolio p;
  assert(p.holdings.empty());
  std::cout << "test_empty_portfolio: PASS\n";
}

// Tests fractional shares are represented as micro-shares
static void test_fractional_shares_micro_scale() {
  // 0.25 share represented as 250,000 micro-shares
  double input_shares = 0.25;
  long expected_micro_shares = 250000;
  long actual_shares = static_cast<long>(input_shares * portfolio::kPartialShareFactor);
  assert(actual_shares == expected_micro_shares);
  std::cout << "test_fractional_shares_micro_scale: PASS\n";
}

// Runs all portfolio tests
void test_portfolio_all() {
  test_lot_fields();
  test_holding_fields_and_lots();
  test_portfolio_fields();
  test_empty_portfolio();
  test_fractional_shares_micro_scale();
  std::cout << "Portfolio tests: PASS\n";
}
