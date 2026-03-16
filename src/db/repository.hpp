#pragma once

#include "portfolio/holding.hpp"
#include <sqlite3.h>
#include <string>

namespace db {

// Loads portfolio from the database
portfolio::Portfolio load_portfolio(sqlite3* db);

// Opens the database at the given path
sqlite3* open_db(const std::string& path);

// Closes the database
void close_db(sqlite3* db);

}  // namespace db
