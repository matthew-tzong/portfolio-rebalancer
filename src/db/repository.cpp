#include "db/repository.hpp"
#include "db/schema.hpp"
#include <cstring>
#include <iostream>

namespace db {

// Opens the database at the given path
sqlite3* open_db(const std::string& file_path) {
  sqlite3* db_connection = nullptr;
  int result = sqlite3_open(file_path.c_str(), &db_connection);
  if (result != SQLITE_OK) {
    if (db_connection) {
      sqlite3_close(db_connection);
    }
    return nullptr;
  }
  return db_connection;
}

// Closes the database
void close_db(sqlite3* db_connection) {
  if (db_connection) {
    sqlite3_close(db_connection);
  }
}

// Loads the portfolio from the database
portfolio::Portfolio load_portfolio(sqlite3* db_connection) {
  portfolio::Portfolio current_portfolio;
  if (!db_connection) {
    return current_portfolio;
  }
  const char* get_holdings_sql = "SELECT id, ticker, category, shares, target_weight_pct FROM holdings ORDER BY id";
  sqlite3_stmt* holdings_stmt = nullptr;
  int result = sqlite3_prepare_v2(db_connection, get_holdings_sql, -1, &holdings_stmt, nullptr);
  if (result != SQLITE_OK || !holdings_stmt) {
    return current_portfolio;
  }

  // Load holdings
  while (sqlite3_step(holdings_stmt) == SQLITE_ROW) {
    portfolio::Holding holding;
    holding.id = sqlite3_column_int64(holdings_stmt, 0);
    holding.ticker = reinterpret_cast<const char*>(sqlite3_column_text(holdings_stmt, 1));
    holding.category = reinterpret_cast<const char*>(sqlite3_column_text(holdings_stmt, 2));
    holding.shares = sqlite3_column_int64(holdings_stmt, 3);
    holding.target_weight_pct = sqlite3_column_int64(holdings_stmt, 4);
    current_portfolio.holdings.push_back(holding);
  }
  sqlite3_finalize(holdings_stmt);

  const char* get_lots_sql = "SELECT id, holding_id, shares, cost_basis, acquisition_date FROM lots ORDER BY holding_id, id";
  result = sqlite3_prepare_v2(db_connection, get_lots_sql, -1, &holdings_stmt, nullptr);
  if (result != SQLITE_OK || !holdings_stmt) {
    return current_portfolio;
  }

  // Load lots
  while (sqlite3_step(holdings_stmt) == SQLITE_ROW) {
    portfolio::Lot lot;
    lot.id = sqlite3_column_int64(holdings_stmt, 0);
    lot.holding_id = sqlite3_column_int64(holdings_stmt, 1);
    lot.shares = sqlite3_column_int64(holdings_stmt, 2);
    lot.cost_basis = sqlite3_column_int64(holdings_stmt, 3);
    const char* date = reinterpret_cast<const char*>(sqlite3_column_text(holdings_stmt, 4));
    lot.acquisition_date = (date != nullptr) ? date : "";

    // Add lot to the corresponding holding
    for (auto& existing_holding : current_portfolio.holdings) {
      if (existing_holding.id == lot.holding_id) {
        existing_holding.lots.push_back(lot);
        break;
      }
    }
  }
  sqlite3_finalize(holdings_stmt);

  return current_portfolio;
}

}  // namespace db
