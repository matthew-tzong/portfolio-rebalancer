#include "db/repository.hpp"
#include "db/schema.hpp"
#include "portfolio/holding.hpp"
#include "portfolio/valuation.hpp"
#include "prices/yahoo_price_provider.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Formats total scaled amount to USD string.
std::string format_money(int64_t total_scaled_amount) {
  bool is_negative = total_scaled_amount < 0;
  uint64_t absolute_amount = static_cast<uint64_t>(is_negative ? -total_scaled_amount : total_scaled_amount);
  uint64_t dollars = absolute_amount / 10000;
  uint64_t fractional_cents = absolute_amount % 10000;
  std::ostringstream formatted_amount;
  if (is_negative) {
    formatted_amount << "-";
  }
  formatted_amount << dollars << "." << std::setw(4) << std::setfill('0') << fractional_cents;
  return formatted_amount.str();
}

// Prints the valued portfolio to the console
void print_portfolio(const portfolio::ValuedPortfolio& portfolio) {
  std::cout << "Portfolio Summary\n";
  std::cout << "=================\n";
  if (portfolio.holdings.empty()) {
    std::cout << "(empty portfolio)\n";
    return;
  }
  std::cout << "Total Market Value (USD): " << format_money(portfolio.total_market_value) << "\n";
  std::cout << std::fixed << std::setprecision(6);
  for (const auto& holding : portfolio.holdings) {
    std::cout << "\nHolding: " << holding.ticker << " (" << holding.category << ")\n";
    std::cout << "  Shares: " << (static_cast<double>(holding.shares) / static_cast<double>(portfolio::kPartialShareFactor))
              << ", Target: " << (static_cast<double>(holding.target_weight_pct) / 100.0) << "%\n";
    if (holding.current_price.has_value()) {
      std::cout << "  Price (USD): " << format_money(*holding.current_price) << "\n";
      std::cout << "  Holding Market Value (USD): " << format_money(holding.total_market_value) << "\n";
    } else {
      std::cout << "  Price (USD): N/A\n";
      std::cout << "  Holding Market Value (USD): N/A\n";
    }
    std::cout << "  Lots:\n";
    for (const auto& lot : holding.lots) {
      std::cout << "    - " << (static_cast<double>(lot.lot.shares) / static_cast<double>(portfolio::kPartialShareFactor)) << " shares @ "
                << (static_cast<double>(lot.lot.cost_basis) / 10000.0) << " USD cost basis ("
                << lot.lot.acquisition_date << ")";
      if (holding.current_price.has_value()) {
        std::cout << " | MV: " << format_money(lot.total_market_value) << " USD";
      }
      std::cout << "\n";
    }
  }
}

}  // namespace

// Main function
int main(int argc, char* argv[]) {
  // Parse command line arguments
  std::string db_path;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--db" && i + 1 < argc) {
      db_path = argv[++i];
      break;
    }
  }
  // Check if the database path is provided
  if (db_path.empty()) {
    std::cerr << "Usage: rebalance --db <path/to/portfolio.db>\n";
    return 1;
  }

  // Open the database
  auto* db = db::open_db(db_path);
  if (!db) {
    std::cerr << "Error: Could not open database: " << db_path << "\n";
    return 1;
  }

  // Create database if it doesn't exist
  if (!db::create_schema(db)) {
    std::cerr << "Error: Could not create schema\n";
    db::close_db(db);
    return 1;
  }

  // Load the portfolio
  auto portfolio = db::load_portfolio(db);
  // Close the database
  db::close_db(db);

  // Fetch live prices for all tickers in the portfolio
  std::vector<std::string> ticker_list;
  ticker_list.reserve(portfolio.holdings.size());
  for (const auto& holding : portfolio.holdings) {
    ticker_list.push_back(holding.ticker);
  }
  prices::YahooPriceProvider provider;
  auto quotes_map = provider.get_quotes(ticker_list);
  auto portfolio_valuation = portfolio::calculate_portfolio_valuation(portfolio, quotes_map);

  // Print the portfolio with market values
  print_portfolio(portfolio_valuation);
  return 0;
}
