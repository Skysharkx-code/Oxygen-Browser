#ifndef OXYGEN_BROWSER_STORAGE_SQLITE_DB_H_
#define OXYGEN_BROWSER_STORAGE_SQLITE_DB_H_

#include <cstdint>
#include <string>
#include <string_view>

#include "oxygen/browser/storage/sqlite_shim.h"

namespace oxygen::storage {

class SqliteStatement {
 public:
  SqliteStatement(sqlite3* db, std::string_view sql);
  ~SqliteStatement();

  SqliteStatement(const SqliteStatement&) = delete;
  SqliteStatement& operator=(const SqliteStatement&) = delete;

  bool is_valid() const { return stmt_ != nullptr; }

  bool BindInt(int index, int value);
  bool BindInt64(int index, int64_t value);
  bool BindText(int index, std::string_view value);
  bool BindNull(int index);

  int Step();
  int ColumnInt(int col) const;
  int64_t ColumnInt64(int col) const;
  std::string ColumnText(int col) const;

 private:
  sqlite3_stmt* stmt_ = nullptr;
};

class SqliteDatabase {
 public:
  SqliteDatabase() = default;
  ~SqliteDatabase();

  SqliteDatabase(const SqliteDatabase&) = delete;
  SqliteDatabase& operator=(const SqliteDatabase&) = delete;

  bool Open(const std::string& path);
  void Close();
  bool is_open() const { return db_ != nullptr; }

  bool Execute(std::string_view sql);
  SqliteStatement Prepare(std::string_view sql) const;

  int64_t LastInsertRowId() const;
  int Changes() const;
  std::string LastError() const;

 private:
  sqlite3* db_ = nullptr;
};

}  // namespace oxygen::storage

#endif  // OXYGEN_BROWSER_STORAGE_SQLITE_DB_H_
