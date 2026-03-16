#include "db/schema.hpp"
#include <cstring>

namespace db {

// Creates all tables by executing the SQL schema
bool create_schema(sqlite3* db_connection) {
  char* err_msg = nullptr;
  int result = sqlite3_exec(db_connection, SCHEMA_SQL, nullptr, nullptr, &err_msg);
  if (result != SQLITE_OK) {
    if (err_msg) {
      sqlite3_free(err_msg);
    }
    return false;
  }
  return true;
}

}  // namespace db
