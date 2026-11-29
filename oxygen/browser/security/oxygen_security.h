#ifndef OXYGEN_BROWSER_SECURITY_OXYGEN_SECURITY_H_
#define OXYGEN_BROWSER_SECURITY_OXYGEN_SECURITY_H_

#include <string>
#include <string_view>

namespace oxygen::security {

enum class DownloadRiskLevel {
  kSafe = 0,
  kWarnExecutableOrArchive = 1,
  kBlockedMaliciousHost = 2
};

class OxygenSecurityManager {
 public:
  bool https_first_enabled() const { return https_first_enabled_; }
  void set_https_first_enabled(bool enabled) { https_first_enabled_ = enabled; }

  std::string UpgradeUrlToHttpsIfNeeded(std::string_view url) const;
  DownloadRiskLevel EvaluateDownloadRisk(std::string_view filename,
                                         std::string_view source_url) const;

 private:
  bool https_first_enabled_ = true;
};

}  // namespace oxygen::security

#endif  // OXYGEN_BROWSER_SECURITY_OXYGEN_SECURITY_H_
