#include "oxygen/browser/storage/sqlite_db.h"

namespace oxygen::storage {

SqliteStatement::SqliteStatement(sqlite3* db, std::string_view sql) {
  if (!db) return;
  if (sqlite3_prepare_v2(db, sql.data(), static_cast<int>(sql.size()), &stmt_, nullptr) !=
      SQLITE_OK) {
    stmt_ = nullptr;
  }
}

SqliteStatement::~SqliteStatement() {
  if (stmt_) {
    sqlite3_finalize(stmt_);
    stmt_ = nullptr;
  }
}

bool SqliteStatement::BindInt(int index, int value) {
  return stmt_ && sqlite3_bind_int(stmt_, index, value) == SQLITE_OK;
}

bool SqliteStatement::BindInt64(int index, int64_t value) {
  return stmt_ && sqlite3_bind_int64(stmt_, index, value) == SQLITE_OK;
}

bool SqliteStatement::BindText(int index, std::string_view value) {
  return stmt_ && sqlite3_bind_text(stmt_, index, value.data(),
                                    static_cast<int>(value.size()),
                                    SQLITE_TRANSIENT) == SQLITE_OK;
}

bool SqliteStatement::BindNull(int index) {
  return stmt_ && sqlite3_bind_null(stmt_, index) == SQLITE_OK;
}

int SqliteStatement::Step() {
  return stmt_ ? sqlite3_step(stmt_) : -1;
}

int SqliteStatement::ColumnInt(int col) const {
  return stmt_ ? sqlite3_column_int(stmt_, col) : 0;
}

int64_t SqliteStatement::ColumnInt64(int col) const {
  return stmt_ ? sqlite3_column_int64(stmt_, col) : 0;
}

std::string SqliteStatement::ColumnText(int col) const {
  if (!stmt_) return {};
  const unsigned char* ptr = sqlite3_column_text(stmt_, col);
  return ptr ? reinterpret_cast<const char*>(ptr) : std::string{};
}

SqliteDatabase::~SqliteDatabase() {
  Close();
}

bool SqliteDatabase::Open(const std::string& path) {
  Close();
  int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX;
  if (sqlite3_open_v2(path.c_str(), &db_, flags, nullptr) != SQLITE_OK) {
    Close();
    return false;
  }
  Execute("PRAGMA journal_mode=WAL;");
  Execute("PRAGMA synchronous=NORMAL;");
  Execute("PRAGMA foreign_keys=ON;");
  return true;
}

void SqliteDatabase::Close() {
  if (db_) {
    sqlite3_close_v2(db_);
    db_ = nullptr;
  }
}

bool SqliteDatabase::Execute(std::string_view sql) {
  if (!db_) return false;
  std::string query(sql);
  char* err = nullptr;
  int rc = sqlite3_exec(db_, query.c_str(), nullptr, nullptr, &err);
  if (err) sqlite3_free(err);
  return rc == SQLITE_OK;
}

SqliteStatement SqliteDatabase::Prepare(std::string_view sql) const {
  return SqliteStatement(db_, sql);
}

int64_t SqliteDatabase::LastInsertRowId() const {
  return db_ ? sqlite3_last_insert_rowid(db_) : 0;
}

int SqliteDatabase::Changes() const {
  return db_ ? sqlite3_changes(db_) : 0;
}

std::string SqliteDatabase::LastError() const {
  return db_ ? sqlite3_errmsg(db_) : "Database not open";
}

}  // namespace oxygen::storage
