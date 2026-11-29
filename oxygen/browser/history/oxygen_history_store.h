#ifndef OXYGEN_BROWSER_HISTORY_OXYGEN_HISTORY_STORE_H_
#define OXYGEN_BROWSER_HISTORY_OXYGEN_HISTORY_STORE_H_

#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "oxygen/browser/storage/sqlite_db.h"

namespace oxygen::history {

struct HistoryEntry {
  int64_t id = 0;
  std::string url;
  std::string title;
  int64_t visit_count = 0;
  int64_t last_visit_ms = 0;
};

struct SearchQueryEntry {
  int64_t id = 0;
  std::string query;
  std::string engine_name;
  int64_t timestamp_ms = 0;
};

class OxygenHistoryStore {
 public:
  explicit OxygenHistoryStore(bool is_incognito = false);
  ~OxygenHistoryStore() = default;

  // Инициализация локальной SQLite БД (для Incognito БД на диске не открывается)
  bool Initialize(const std::string& db_path);

  // Запись посещения сайта (в Incognito не записывается в постоянную историю)
  bool RecordVisit(std::string_view url, std::string_view title, int64_t timestamp_ms);

  // Запись поискового запроса
  bool RecordSearchQuery(std::string_view query,
                         std::string_view engine_name,
                         int64_t timestamp_ms);

  // Поиск и фильтрация по датам (from_ms / to_ms == 0 отключают границу)
  std::vector<HistoryEntry> QueryHistory(std::string_view search_term = "",
                                         int64_t from_ms = 0,
                                         int64_t to_ms = 0,
                                         int limit = 100) const;

  std::vector<SearchQueryEntry> QuerySearchHistory(std::string_view search_term = "",
                                                   int limit = 50) const;

  bool DeleteEntryById(int64_t id);
  bool ClearHistoryRange(int64_t from_ms, int64_t to_ms);
  bool ClearAllHistory();

  void SetSaveSearchQueries(bool enabled);
  bool save_search_queries() const { return save_search_queries_; }
  bool is_incognito() const { return is_incognito_; }

 private:
  bool CreateSchema();

  bool is_incognito_ = false;
  bool save_search_queries_ = true;
  mutable std::mutex mutex_;
  storage::SqliteDatabase db_;
};

}  // namespace oxygen::history

#endif  // OXYGEN_BROWSER_HISTORY_OXYGEN_HISTORY_STORE_H_
