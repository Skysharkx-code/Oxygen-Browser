#ifndef OXYGEN_BROWSER_UPDATE_OXYGEN_UPDATE_MANAGER_H_
#define OXYGEN_BROWSER_UPDATE_OXYGEN_UPDATE_MANAGER_H_

#include <string>
#include <string_view>
#include <vector>

namespace oxygen::update {

enum class UpdateChannel {
  kStable = 0,
  kBeta = 1,
};

struct ReleaseMetadata {
  std::string oxygen_version;
  std::string firefox_esr_base;
  std::string release_date;
  std::string download_url;
  std::string sha256_hex;
  bool signature_verified = false;
  std::vector<std::string> security_advisories;
};

struct UpdateCheckResult {
  bool update_available = false;
  bool verified = false;
  std::string status_message;
  ReleaseMetadata candidate;
};

class OxygenUpdateManager {
 public:
  OxygenUpdateManager();
  ~OxygenUpdateManager() = default;

  void SetChannel(UpdateChannel channel) { channel_ = channel; }
  UpdateChannel channel() const { return channel_; }

  void SetAutoUpdateEnabled(bool enabled) { auto_update_enabled_ = enabled; }
  bool auto_update_enabled() const { return auto_update_enabled_; }

  std::string GetUpdateManifestEndpoint() const;

  UpdateCheckResult EvaluateRelease(const ReleaseMetadata& remote_release,
                                    std::string_view downloaded_sha256_hex) const;

 private:
  static int CompareSemver(std::string_view a, std::string_view b);

  UpdateChannel channel_ = UpdateChannel::kStable;
  bool auto_update_enabled_ = true;
  std::string current_oxygen_version_ = "1.0.0";
  std::string current_esr_base_ = "153.8.0esr";
};

}  // namespace oxygen::update

#endif  // OXYGEN_BROWSER_UPDATE_OXYGEN_UPDATE_MANAGER_H_
