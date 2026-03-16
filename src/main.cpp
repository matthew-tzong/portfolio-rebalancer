#include "db/repository.hpp"
#include "db/schema.hpp"
#include "portfolio/holding.hpp"
#include <iostream>
#include <iomanip>
#include <string>

namespace {

// Prints the portfolio to the console
void print_portfolio(const portfolio::Portfolio& portfolio) {
  std::cout << "Portfolio Summary\n";
  std::cout << "=================\n";
  if (portfolio.holdings.empty()) {
    std::cout << "(empty portfolio)\n";
    return;
  }
  std::cout << std::fixed << std::setprecision(6);
  for (const auto& holding : portfolio.holdings) {
    std::cout << "\nHolding: " << holding.ticker << " (" << holding.category << ")\n";
    std::cout << "  Shares: " << (static_cast<double>(holding.shares) / static_cast<double>(portfolio::kPartialShareFactor))
              << ", Target: " << (static_cast<double>(holding.target_weight_pct) / 100.0) << "%\n";
    std::cout << "  Lots:\n";
    for (const auto& lot : holding.lots) {
      std::cout << "    - " << (static_cast<double>(lot.shares) / static_cast<double>(portfolio::kPartialShareFactor)) << " shares @ "
                << (static_cast<double>(lot.cost_basis) / 10000.0) << " USD ("
                << lot.acquisition_date << ")\n";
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

  // Print the portfolio
  print_portfolio(portfolio);
  return 0;
}
