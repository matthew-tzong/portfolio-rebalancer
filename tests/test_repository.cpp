#include "db/repository.hpp"
#include "db/schema.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <string>
#include <unistd.h>

using namespace db;
using namespace portfolio;

// Creates a temporary database path
static std::string make_temp_db_path() {
  char tmp_path[] = "/tmp/portfolio_test_XXXXXX";
  int fd = mkstemp(tmp_path);
  if (fd >= 0) {
    close(fd);
  }
  return std::string(tmp_path);
}

// Tests loading an empty database
static void test_load_empty_db() {
  std::string path = make_temp_db_path();
  sqlite3* db_connection = open_db(path);
  assert(db_connection != nullptr);
  assert(create_schema(db_connection));
  Portfolio portfolio = load_portfolio(db_connection);
  assert(portfolio.holdings.empty());
  close_db(db_connection);
  std::remove(path.c_str());
  std::cout << "test_load_empty_db: PASS\n";
}

// Tests loading a database with holdings and lots
static void test_load_portfolio_with_holdings_and_lots() {
  std::string path = make_temp_db_path();
  sqlite3* db_connection = open_db(path);
  assert(db_connection != nullptr);
  assert(create_schema(db_connection));
  // Insert holdings and lots into the database
  const char* insert = R"(
    INSERT INTO holdings (ticker, category, shares, target_weight_pct) VALUES
      ('VOO', 'US Equity', 100000000, 2500),
      ('BND', 'Bonds', 50500000, 1500);
    INSERT INTO lots (holding_id, shares, cost_basis, acquisition_date) VALUES
      (1, 100000000, 4000000, '2022-01-15'),
      (2, 50500000, 2500000, '2023-06-01');
  )";
  char* err_msg = nullptr;
  int result = sqlite3_exec(db_connection, insert, nullptr, nullptr, &err_msg);
  assert(result == SQLITE_OK);
  if (err_msg) {
    sqlite3_free(err_msg);
  }

  // Load the portfolio from the database
  Portfolio portfolio = load_portfolio(db_connection);
  assert(portfolio.holdings.size() == 2);
  assert(portfolio.holdings[0].ticker == "VOO");
  assert(portfolio.holdings[0].category == "US Equity");
  assert(portfolio.holdings[0].shares == 100000000);
  assert(portfolio.holdings[0].target_weight_pct == 2500);
  assert(portfolio.holdings[0].lots.size() == 1);
  assert(portfolio.holdings[0].lots[0].shares == 100000000);
  assert(portfolio.holdings[0].lots[0].cost_basis == 4000000);
  assert(portfolio.holdings[0].lots[0].acquisition_date == "2022-01-15");
  assert(portfolio.holdings[1].ticker == "BND");
  assert(portfolio.holdings[1].category == "Bonds");
  assert(portfolio.holdings[1].shares == 50500000);
  assert(portfolio.holdings[1].target_weight_pct == 1500);
  assert(portfolio.holdings[1].lots.size() == 1);
  assert(portfolio.holdings[1].lots[0].shares == 50500000);
  assert(portfolio.holdings[1].lots[0].cost_basis == 2500000);
  assert(portfolio.holdings[1].lots[0].acquisition_date == "2023-06-01");
  close_db(db_connection);
  std::remove(path.c_str());
  std::cout << "test_load_portfolio_with_holdings_and_lots: PASS\n";
}

// Tests loading a null database returns an empty portfolio
static void test_load_null_db_returns_empty() {
  Portfolio portfolio = load_portfolio(nullptr);
  assert(portfolio.holdings.empty());
  std::cout << "test_load_null_db_returns_empty: PASS\n";
}

// Tests opening an invalid path returns null
static void test_open_invalid_path_returns_null() {
  sqlite3* db_connection = open_db("/nonexistent/path/xyz.db");
  assert(db_connection == nullptr);
  std::cout << "test_open_invalid_path_returns_null: PASS\n";
}

// Runs all repository tests
void test_repository_all() {
  test_load_null_db_returns_empty();
  test_open_invalid_path_returns_null();
  test_load_empty_db();
  test_load_portfolio_with_holdings_and_lots();
  std::cout << "Repository tests: PASS\n";
}
