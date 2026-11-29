#include "oxygen/browser/downloads/oxygen_download_manager.h"

namespace oxygen::downloads {

OxygenDownloadManager::OxygenDownloadManager(
    const security::OxygenSecurityManager& security_mgr)
    : security_mgr_(security_mgr) {}

bool OxygenDownloadManager::Initialize(const std::string& db_path) {
  std::lock_guard lock(mutex_);
  if (!db_.Open(db_path)) return false;

  return db_.Execute(
      "CREATE TABLE IF NOT EXISTS downloads ("
      "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
      "  url TEXT NOT NULL,"
      "  filename TEXT NOT NULL,"
      "  save_path TEXT NOT NULL,"
      "  mime_type TEXT NOT NULL,"
      "  bytes_received INTEGER NOT NULL DEFAULT 0,"
      "  total_bytes INTEGER NOT NULL DEFAULT 0,"
      "  speed_bytes_per_sec INTEGER NOT NULL DEFAULT 0,"
      "  eta_seconds INTEGER NOT NULL DEFAULT -1,"
      "  supports_range_resume INTEGER NOT NULL DEFAULT 1,"
      "  state INTEGER NOT NULL DEFAULT 0,"
      "  risk_level INTEGER NOT NULL DEFAULT 0,"
      "  started_at_ms INTEGER NOT NULL"
      ");");
}

int64_t OxygenDownloadManager::StartDownload(std::string_view url,
                                             std::string_view filename,
                                             std::string_view save_dir,
                                             std::string_view mime_type,
                                             int64_t total_bytes,
                                             bool supports_range_resume,
                                             int64_t started_at_ms) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open() || url.empty() || filename.empty()) return 0;

  std::string full_path(save_dir);
  if (!full_path.empty() && full_path.back() != '/' && full_path.back() != '\\') {
    full_path.push_back('/');
  }
  full_path.append(filename);

  auto risk = security_mgr_.EvaluateDownloadRisk(filename, url);

  auto stmt = db_.Prepare(
      "INSERT INTO downloads "
      "(url, filename, save_path, mime_type, bytes_received, total_bytes, "
      " supports_range_resume, state, risk_level, started_at_ms) "
      "VALUES (?1, ?2, ?3, ?4, 0, ?5, ?6, ?7, ?8, ?9);");
  stmt.BindText(1, url);
  stmt.BindText(2, filename);
  stmt.BindText(3, full_path);
  stmt.BindText(4, mime_type);
  stmt.BindInt64(5, total_bytes);
  stmt.BindInt(6, supports_range_resume ? 1 : 0);
  stmt.BindInt(7, static_cast<int>(DownloadState::kInProgress));
  stmt.BindInt(8, static_cast<int>(risk));
  stmt.BindInt64(9, started_at_ms);

  if (stmt.Step() != SQLITE_DONE) return 0;
  return db_.LastInsertRowId();
}

bool OxygenDownloadManager::UpdateProgress(int64_t id,
                                           int64_t bytes_received,
                                           int64_t speed_bytes_per_sec) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open()) return false;

  auto get_stmt = db_.Prepare("SELECT total_bytes, state FROM downloads WHERE id = ?1;");
  get_stmt.BindInt64(1, id);
  if (get_stmt.Step() != SQLITE_ROW) return false;

  int64_t total_bytes = get_stmt.ColumnInt64(0);
  auto state = static_cast<DownloadState>(get_stmt.ColumnInt(1));
  if (state != DownloadState::kInProgress) return false;

  int64_t eta = -1;
  if (total_bytes > 0 && bytes_received < total_bytes && speed_bytes_per_sec > 0) {
    eta = (total_bytes - bytes_received) / speed_bytes_per_sec;
  }

  DownloadState next_state =
      (total_bytes > 0 && bytes_received >= total_bytes) ? DownloadState::kCompleted
                                                         : DownloadState::kInProgress;
  if (next_state == DownloadState::kCompleted) {
    eta = 0;
    speed_bytes_per_sec = 0;
  }

  auto upd = db_.Prepare(
      "UPDATE downloads SET bytes_received = ?1, speed_bytes_per_sec = ?2, "
      "eta_seconds = ?3, state = ?4 WHERE id = ?5;");
  upd.BindInt64(1, bytes_received);
  upd.BindInt64(2, speed_bytes_per_sec);
  upd.BindInt64(3, eta);
  upd.BindInt(4, static_cast<int>(next_state));
  upd.BindInt64(5, id);
  return upd.Step() == SQLITE_DONE;
}

bool OxygenDownloadManager::PauseDownload(int64_t id) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open()) return false;
  auto stmt = db_.Prepare(
      "UPDATE downloads SET state = ?1, speed_bytes_per_sec = 0, eta_seconds = -1 "
      "WHERE id = ?2 AND state = ?3 AND supports_range_resume = 1;");
  stmt.BindInt(1, static_cast<int>(DownloadState::kPaused));
  stmt.BindInt64(2, id);
  stmt.BindInt(3, static_cast<int>(DownloadState::kInProgress));
  return stmt.Step() == SQLITE_DONE && db_.Changes() > 0;
}

bool OxygenDownloadManager::ResumeDownload(int64_t id) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open()) return false;
  auto stmt = db_.Prepare(
      "UPDATE downloads SET state = ?1 WHERE id = ?2 AND state = ?3;");
  stmt.BindInt(1, static_cast<int>(DownloadState::kInProgress));
  stmt.BindInt64(2, id);
  stmt.BindInt(3, static_cast<int>(DownloadState::kPaused));
  return stmt.Step() == SQLITE_DONE && db_.Changes() > 0;
}

bool OxygenDownloadManager::CancelDownload(int64_t id) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open()) return false;
  auto stmt = db_.Prepare(
      "UPDATE downloads SET state = ?1, speed_bytes_per_sec = 0, eta_seconds = -1 "
      "WHERE id = ?2 AND (state = ?3 OR state = ?4);");
  stmt.BindInt(1, static_cast<int>(DownloadState::kCancelled));
  stmt.BindInt64(2, id);
  stmt.BindInt(3, static_cast<int>(DownloadState::kInProgress));
  stmt.BindInt(4, static_cast<int>(DownloadState::kPaused));
  return stmt.Step() == SQLITE_DONE && db_.Changes() > 0;
}

bool OxygenDownloadManager::RetryDownload(int64_t id, int64_t new_started_at_ms) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open()) return false;
  auto stmt = db_.Prepare(
      "UPDATE downloads SET state = ?1, bytes_received = 0, speed_bytes_per_sec = 0, "
      "eta_seconds = -1, started_at_ms = ?2 "
      "WHERE id = ?3 AND (state = ?4 OR state = ?5);");
  stmt.BindInt(1, static_cast<int>(DownloadState::kInProgress));
  stmt.BindInt64(2, new_started_at_ms);
  stmt.BindInt64(3, id);
  stmt.BindInt(4, static_cast<int>(DownloadState::kCancelled));
  stmt.BindInt(5, static_cast<int>(DownloadState::kFailed));
  return stmt.Step() == SQLITE_DONE && db_.Changes() > 0;
}

std::optional<DownloadItem> OxygenDownloadManager::GetDownload(int64_t id) const {
  std::lock_guard lock(mutex_);
  if (!db_.is_open()) return std::nullopt;

  auto stmt = db_.Prepare(
      "SELECT id, url, filename, save_path, mime_type, bytes_received, total_bytes, "
      "speed_bytes_per_sec, eta_seconds, supports_range_resume, state, risk_level, started_at_ms "
      "FROM downloads WHERE id = ?1;");
  stmt.BindInt64(1, id);
  if (stmt.Step() != SQLITE_ROW) return std::nullopt;

  DownloadItem item;
  item.id = stmt.ColumnInt64(0);
  item.url = stmt.ColumnText(1);
  item.filename = stmt.ColumnText(2);
  item.save_path = stmt.ColumnText(3);
  item.mime_type = stmt.ColumnText(4);
  item.bytes_received = stmt.ColumnInt64(5);
  item.total_bytes = stmt.ColumnInt64(6);
  item.speed_bytes_per_sec = stmt.ColumnInt64(7);
  item.eta_seconds = stmt.ColumnInt64(8);
  item.supports_range_resume = stmt.ColumnInt(9) != 0;
  item.state = static_cast<DownloadState>(stmt.ColumnInt(10));
  item.risk_level = static_cast<security::DownloadRiskLevel>(stmt.ColumnInt(11));
  item.started_at_ms = stmt.ColumnInt64(12);
  return item;
}

std::vector<DownloadItem> OxygenDownloadManager::ListDownloads(
    std::string_view search_query) const {
  std::lock_guard lock(mutex_);
  std::vector<DownloadItem> items;
  if (!db_.is_open()) return items;

  std::string pat = "%" + std::string(search_query) + "%";
  auto stmt = db_.Prepare(
      "SELECT id, url, filename, save_path, mime_type, bytes_received, total_bytes, "
      "speed_bytes_per_sec, eta_seconds, supports_range_resume, state, risk_level, started_at_ms "
      "FROM downloads WHERE filename LIKE ?1 OR url LIKE ?1 ORDER BY started_at_ms DESC;");
  stmt.BindText(1, pat);
  while (stmt.Step() == SQLITE_ROW) {
    DownloadItem item;
    item.id = stmt.ColumnInt64(0);
    item.url = stmt.ColumnText(1);
    item.filename = stmt.ColumnText(2);
    item.save_path = stmt.ColumnText(3);
    item.mime_type = stmt.ColumnText(4);
    item.bytes_received = stmt.ColumnInt64(5);
    item.total_bytes = stmt.ColumnInt64(6);
    item.speed_bytes_per_sec = stmt.ColumnInt64(7);
    item.eta_seconds = stmt.ColumnInt64(8);
    item.supports_range_resume = stmt.ColumnInt(9) != 0;
    item.state = static_cast<DownloadState>(stmt.ColumnInt(10));
    item.risk_level = static_cast<security::DownloadRiskLevel>(stmt.ColumnInt(11));
    item.started_at_ms = stmt.ColumnInt64(12);
    items.push_back(std::move(item));
  }
  return items;
}

int OxygenDownloadManager::ClearFinishedDownloads() {
  std::lock_guard lock(mutex_);
  if (!db_.is_open()) return 0;
  auto stmt = db_.Prepare("DELETE FROM downloads WHERE state IN (?1, ?2, ?3);");
  stmt.BindInt(1, static_cast<int>(DownloadState::kCompleted));
  stmt.BindInt(2, static_cast<int>(DownloadState::kCancelled));
  stmt.BindInt(3, static_cast<int>(DownloadState::kFailed));
  stmt.Step();
  return db_.Changes();
}

}  // namespace oxygen::downloads
