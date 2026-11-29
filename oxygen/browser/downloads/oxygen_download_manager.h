#ifndef OXYGEN_BROWSER_DOWNLOADS_OXYGEN_DOWNLOAD_MANAGER_H_
#define OXYGEN_BROWSER_DOWNLOADS_OXYGEN_DOWNLOAD_MANAGER_H_

#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "oxygen/browser/security/oxygen_security.h"
#include "oxygen/browser/storage/sqlite_db.h"

namespace oxygen::downloads {

enum class DownloadState {
  kInProgress = 0,
  kPaused = 1,
  kCompleted = 2,
  kCancelled = 3,
  kFailed = 4
};

struct DownloadItem {
  int64_t id = 0;
  std::string url;
  std::string filename;
  std::string save_path;
  std::string mime_type;
  int64_t bytes_received = 0;
  int64_t total_bytes = 0;
  int64_t speed_bytes_per_sec = 0;
  int64_t eta_seconds = -1;
  bool supports_range_resume = true;
  DownloadState state = DownloadState::kInProgress;
  security::DownloadRiskLevel risk_level = security::DownloadRiskLevel::kSafe;
  int64_t started_at_ms = 0;
};

class OxygenDownloadManager {
 public:
  explicit OxygenDownloadManager(const security::OxygenSecurityManager& security_mgr);
  ~OxygenDownloadManager() = default;

  bool Initialize(const std::string& db_path);

  int64_t StartDownload(std::string_view url,
                        std::string_view filename,
                        std::string_view save_dir,
                        std::string_view mime_type,
                        int64_t total_bytes,
                        bool supports_range_resume,
                        int64_t started_at_ms);

  bool UpdateProgress(int64_t id, int64_t bytes_received, int64_t speed_bytes_per_sec);
  bool PauseDownload(int64_t id);
  bool ResumeDownload(int64_t id);
  bool CancelDownload(int64_t id);
  bool RetryDownload(int64_t id, int64_t new_started_at_ms);

  std::optional<DownloadItem> GetDownload(int64_t id) const;
  std::vector<DownloadItem> ListDownloads(std::string_view search_query = "") const;
  int ClearFinishedDownloads();

 private:
  const security::OxygenSecurityManager& security_mgr_;
  mutable std::mutex mutex_;
  storage::SqliteDatabase db_;
};

}  // namespace oxygen::downloads

#endif  // OXYGEN_BROWSER_DOWNLOADS_OXYGEN_DOWNLOAD_MANAGER_H_
