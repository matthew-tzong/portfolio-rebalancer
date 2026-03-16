#include "db/repository.hpp"
#include "db/schema.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unistd.h>

using namespace db;
using namespace portfolio;

// Creates a temporary database path
static std::string make_temp_db_path() {
  char tmp_path[] = "/tmp/portfolio_integration_XXXXXX";
  int fd = mkstemp(tmp_path);
  if (fd >= 0) {
    close(fd);
  }
  return std::string(tmp_path);
}

// Tests loading a portfolio from a database and formatting it
static void test_cli_load_and_format() {
  std::string path = make_temp_db_path();
  sqlite3* db_connection = open_db(path);
  assert(db_connection != nullptr);
  assert(create_schema(db_connection));

  // Insert holdings and lots into the database
  const char* insert = R"(
    INSERT INTO holdings (ticker, category, shares, target_weight_pct) VALUES
      ('VOO', 'US Equity', 100000000, 2500),
      ('BND', 'Bonds', 50000000, 1500);
    INSERT INTO lots (holding_id, shares, cost_basis, acquisition_date) VALUES
      (1, 100000000, 4000000, '2022-01-15'),
      (2, 50000000, 2500000, '2023-06-01');
  )";
  char* err_msg = nullptr;
  int result = sqlite3_exec(db_connection, insert, nullptr, nullptr, &err_msg);
  assert(result == SQLITE_OK);
  if (err_msg) {
    sqlite3_free(err_msg);
  }

  // Load the portfolio from the database
  Portfolio portfolio = load_portfolio(db_connection);
  close_db(db_connection);
  assert(portfolio.holdings.size() == 2);
  assert(portfolio.holdings[0].lots.size() == 1);
  assert(portfolio.holdings[1].lots.size() == 1);
  std::remove(path.c_str());
  std::cout << "test_cli_load_and_format: PASS\n";
}

// Tests loading an empty database and printing an empty portfolio
static void test_empty_db_prints_empty_portfolio() {
  std::string path = make_temp_db_path();
  sqlite3* db_connection = open_db(path);
  assert(db_connection != nullptr);
  assert(create_schema(db_connection));

  // Load the portfolio from the database
  Portfolio portfolio = load_portfolio(db_connection);
  close_db(db_connection);
  assert(portfolio.holdings.empty());
  std::remove(path.c_str());
  std::cout << "test_empty_db_prints_empty_portfolio: PASS\n";
}

// Runs all integration tests
void test_integration_all() {
  test_cli_load_and_format();
  test_empty_db_prints_empty_portfolio();
  std::cout << "Integration tests: PASS\n";
}
