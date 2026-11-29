#include "oxygen/browser/history/oxygen_history_store.h"

namespace oxygen::history {

OxygenHistoryStore::OxygenHistoryStore(bool is_incognito) : is_incognito_(is_incognito) {}

bool OxygenHistoryStore::Initialize(const std::string& db_path) {
  std::lock_guard lock(mutex_);
  if (is_incognito_) {
    // В режиме инкогнито постоянное хранилище не создаётся и не модифицируется
    return true;
  }
  if (!db_.Open(db_path)) return false;
  return CreateSchema();
}

bool OxygenHistoryStore::CreateSchema() {
  return db_.Execute(
             "CREATE TABLE IF NOT EXISTS urls ("
             "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
             "  url TEXT NOT NULL UNIQUE,"
             "  title TEXT NOT NULL,"
             "  visit_count INTEGER NOT NULL DEFAULT 1,"
             "  last_visit_ms INTEGER NOT NULL"
             ");") &&
         db_.Execute(
             "CREATE TABLE IF NOT EXISTS visits ("
             "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
             "  url_id INTEGER NOT NULL REFERENCES urls(id) ON DELETE CASCADE,"
             "  visit_time_ms INTEGER NOT NULL"
             ");") &&
         db_.Execute(
             "CREATE INDEX IF NOT EXISTS idx_visits_time ON visits(visit_time_ms);") &&
         db_.Execute(
             "CREATE TABLE IF NOT EXISTS search_queries ("
             "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
             "  query TEXT NOT NULL,"
             "  engine_name TEXT NOT NULL,"
             "  timestamp_ms INTEGER NOT NULL"
             ");");
}

bool OxygenHistoryStore::RecordVisit(std::string_view url,
                                     std::string_view title,
                                     int64_t timestamp_ms) {
  std::lock_guard lock(mutex_);
  if (is_incognito_) return false;
  if (!db_.is_open() || url.empty()) return false;

  db_.Execute("BEGIN IMMEDIATE;");

  auto upsert = db_.Prepare(
      "INSERT INTO urls (url, title, visit_count, last_visit_ms) "
      "VALUES (?1, ?2, 1, ?3) "
      "ON CONFLICT(url) DO UPDATE SET "
      "  title = excluded.title,"
      "  visit_count = urls.visit_count + 1,"
      "  last_visit_ms = MAX(urls.last_visit_ms, excluded.last_visit_ms);");
  upsert.BindText(1, url);
  upsert.BindText(2, title.empty() ? url : title);
  upsert.BindInt64(3, timestamp_ms);
  if (upsert.Step() != SQLITE_DONE) {
    db_.Execute("ROLLBACK;");
    return false;
  }

  auto get_id = db_.Prepare("SELECT id FROM urls WHERE url = ?1;");
  get_id.BindText(1, url);
  if (get_id.Step() != SQLITE_ROW) {
    db_.Execute("ROLLBACK;");
    return false;
  }
  int64_t url_id = get_id.ColumnInt64(0);

  auto ins_visit = db_.Prepare("INSERT INTO visits (url_id, visit_time_ms) VALUES (?1, ?2);");
  ins_visit.BindInt64(1, url_id);
  ins_visit.BindInt64(2, timestamp_ms);
  if (ins_visit.Step() != SQLITE_DONE) {
    db_.Execute("ROLLBACK;");
    return false;
  }

  return db_.Execute("COMMIT;");
}

bool OxygenHistoryStore::RecordSearchQuery(std::string_view query,
                                           std::string_view engine_name,
                                           int64_t timestamp_ms) {
  std::lock_guard lock(mutex_);
  if (is_incognito_ || !save_search_queries_) return true;
  if (!db_.is_open() || query.empty()) return false;

  auto stmt = db_.Prepare(
      "INSERT INTO search_queries (query, engine_name, timestamp_ms) VALUES (?1, ?2, ?3);");
  stmt.BindText(1, query);
  stmt.BindText(2, engine_name);
  stmt.BindInt64(3, timestamp_ms);
  return stmt.Step() == SQLITE_DONE;
}

std::vector<HistoryEntry> OxygenHistoryStore::QueryHistory(std::string_view search_term,
                                                           int64_t from_ms,
                                                           int64_t to_ms,
                                                           int limit) const {
  std::lock_guard lock(mutex_);
  std::vector<HistoryEntry> results;
  if (is_incognito_ || !db_.is_open()) return results;

  std::string pattern = "%" + std::string(search_term) + "%";
  auto stmt = db_.Prepare(
      "SELECT id, url, title, visit_count, last_visit_ms "
      "FROM urls "
      "WHERE (url LIKE ?1 OR title LIKE ?1) "
      "  AND (?2 <= 0 OR last_visit_ms >= ?2) "
      "  AND (?3 <= 0 OR last_visit_ms <= ?3) "
      "ORDER BY last_visit_ms DESC "
      "LIMIT ?4;");
  stmt.BindText(1, pattern);
  stmt.BindInt64(2, from_ms);
  stmt.BindInt64(3, to_ms);
  stmt.BindInt(4, limit);

  while (stmt.Step() == SQLITE_ROW) {
    HistoryEntry item;
    item.id = stmt.ColumnInt64(0);
    item.url = stmt.ColumnText(1);
    item.title = stmt.ColumnText(2);
    item.visit_count = stmt.ColumnInt64(3);
    item.last_visit_ms = stmt.ColumnInt64(4);
    results.push_back(std::move(item));
  }
  return results;
}

std::vector<SearchQueryEntry> OxygenHistoryStore::QuerySearchHistory(
    std::string_view search_term,
    int limit) const {
  std::lock_guard lock(mutex_);
  std::vector<SearchQueryEntry> results;
  if (is_incognito_ || !db_.is_open()) return results;

  std::string pattern = "%" + std::string(search_term) + "%";
  auto stmt = db_.Prepare(
      "SELECT id, query, engine_name, timestamp_ms "
      "FROM search_queries "
      "WHERE query LIKE ?1 "
      "ORDER BY timestamp_ms DESC "
      "LIMIT ?2;");
  stmt.BindText(1, pattern);
  stmt.BindInt(2, limit);

  while (stmt.Step() == SQLITE_ROW) {
    SearchQueryEntry entry;
    entry.id = stmt.ColumnInt64(0);
    entry.query = stmt.ColumnText(1);
    entry.engine_name = stmt.ColumnText(2);
    entry.timestamp_ms = stmt.ColumnInt64(3);
    results.push_back(std::move(entry));
  }
  return results;
}

bool OxygenHistoryStore::DeleteEntryById(int64_t id) {
  std::lock_guard lock(mutex_);
  if (is_incognito_ || !db_.is_open()) return false;
  auto stmt = db_.Prepare("DELETE FROM urls WHERE id = ?1;");
  stmt.BindInt64(1, id);
  return stmt.Step() == SQLITE_DONE;
}

bool OxygenHistoryStore::ClearHistoryRange(int64_t from_ms, int64_t to_ms) {
  std::lock_guard lock(mutex_);
  if (is_incognito_ || !db_.is_open()) return false;

  db_.Execute("BEGIN IMMEDIATE;");
  auto del_visits =
      db_.Prepare("DELETE FROM visits WHERE visit_time_ms >= ?1 AND visit_time_ms <= ?2;");
  del_visits.BindInt64(1, from_ms);
  del_visits.BindInt64(2, to_ms);
  del_visits.Step();

  auto del_urls =
      db_.Prepare("DELETE FROM urls WHERE last_visit_ms >= ?1 AND last_visit_ms <= ?2;");
  del_urls.BindInt64(1, from_ms);
  del_urls.BindInt64(2, to_ms);
  del_urls.Step();

  auto del_searches = db_.Prepare(
      "DELETE FROM search_queries WHERE timestamp_ms >= ?1 AND timestamp_ms <= ?2;");
  del_searches.BindInt64(1, from_ms);
  del_searches.BindInt64(2, to_ms);
  del_searches.Step();

  return db_.Execute("COMMIT;");
}

bool OxygenHistoryStore::ClearAllHistory() {
  std::lock_guard lock(mutex_);
  if (is_incognito_ || !db_.is_open()) return false;
  return db_.Execute("DELETE FROM visits;") && db_.Execute("DELETE FROM urls;") &&
         db_.Execute("DELETE FROM search_queries;");
}

void OxygenHistoryStore::SetSaveSearchQueries(bool enabled) {
  std::lock_guard lock(mutex_);
  save_search_queries_ = enabled;
}

}  // namespace oxygen::history
