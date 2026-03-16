#pragma once

#include <sqlite3.h>
#include <string>

namespace db {

// Creates all tables
bool create_schema(sqlite3* db);

// SQL for schema creation
inline const char* SCHEMA_SQL = R"(
CREATE TABLE IF NOT EXISTS holdings (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  ticker TEXT NOT NULL,
  category TEXT NOT NULL,
  shares INTEGER NOT NULL DEFAULT 0,
  target_weight_pct INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE IF NOT EXISTS lots (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  holding_id INTEGER NOT NULL,
  shares INTEGER NOT NULL DEFAULT 0,
  cost_basis INTEGER NOT NULL DEFAULT 0,
  acquisition_date TEXT NOT NULL,
  FOREIGN KEY (holding_id) REFERENCES holdings(id)
);

CREATE TABLE IF NOT EXISTS categories (
  category_name TEXT PRIMARY KEY,
  target_weight_pct INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE IF NOT EXISTS proxy_mapping (
  ticker TEXT PRIMARY KEY,
  proxy_ticker TEXT NOT NULL
);
)";

} // namespace db
