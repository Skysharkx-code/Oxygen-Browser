#include "oxygen/browser/security/oxygen_security.h"

#include <algorithm>
#include <cctype>
#include <vector>

namespace oxygen::security {

std::string OxygenSecurityManager::UpgradeUrlToHttpsIfNeeded(std::string_view url) const {
  if (!https_first_enabled_ || url.rfind("http://", 0) != 0) {
    return std::string(url);
  }
  std::string_view rest = url.substr(7);
  if (rest.rfind("localhost", 0) == 0 || rest.rfind("127.0.0.1", 0) == 0 ||
      rest.rfind("192.168.", 0) == 0 || rest.rfind("10.", 0) == 0) {
    return std::string(url);
  }
  return "https://" + std::string(rest);
}

DownloadRiskLevel OxygenSecurityManager::EvaluateDownloadRisk(
    std::string_view filename,
    std::string_view /*source_url*/) const {
  size_t dot = filename.rfind('.');
  if (dot == std::string_view::npos) return DownloadRiskLevel::kSafe;

  std::string ext(filename.substr(dot));
  std::transform(ext.begin(), ext.end(), ext.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

  static const std::vector<std::string> kExecutableExts = {
      ".exe", ".msi", ".bat", ".cmd", ".ps1", ".scr", ".appimage", ".deb", ".rpm", ".sh"};
  for (const auto& candidate : kExecutableExts) {
    if (ext == candidate) {
      return DownloadRiskLevel::kWarnExecutableOrArchive;
    }
  }
  return DownloadRiskLevel::kSafe;
}

}  // namespace oxygen::security
