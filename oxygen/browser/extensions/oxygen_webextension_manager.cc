#include "oxygen/browser/extensions/oxygen_webextension_manager.h"

#include <algorithm>
#include <array>

namespace oxygen::extensions {

namespace {
// Chrome-only API, отсутствующие или отличающиеся в Firefox WebExtensions
constexpr std::array<std::string_view, 9> kChromeOnlyApis = {
    "offscreen",
    "sidePanel",
    "tabGroups",
    "debugger",
    "declarativeContent",
    "pageCapture",
    "system.cpu",
    "system.memory",
    "enterprise.deviceAttributes",
};
}  // namespace

std::vector<std::string> OxygenWebExtensionManager::DetectUnsupportedChromeApis(
    const std::vector<std::string>& permissions) {
  std::vector<std::string> unsupported;
  for (const auto& perm : permissions) {
    for (std::string_view api : kChromeOnlyApis) {
      if (perm == api || perm == ("chrome." + std::string(api))) {
        unsupported.push_back(perm);
      }
    }
  }
  return unsupported;
}

ExtensionInstallResult OxygenWebExtensionManager::InstallExtension(
    WebExtensionRecord record) {
  ExtensionInstallResult result;
  if (record.id.empty() || record.name.empty()) {
    result.installed = false;
    result.diagnostic_message = "Invalid WebExtension manifest: missing id or name.";
    return result;
  }

  if (record.manifest_version != 2 && record.manifest_version != 3) {
    result.installed = false;
    result.diagnostic_message =
        "Unsupported manifest_version: Gecko supports Manifest V2 and Manifest V3.";
    return result;
  }

  result.unsupported_chrome_apis = DetectUnsupportedChromeApis(record.permissions);
  if (!result.unsupported_chrome_apis.empty()) {
    result.has_chrome_compat_warnings = true;
    result.diagnostic_message =
        "Installed with compatibility warnings: some Chrome-only APIs are unavailable in Gecko.";
  } else if (record.source_format == ExtensionSourceFormat::kChromeCrx) {
    result.diagnostic_message =
        "Chrome CRX unpacked & mapped to Gecko WebExtensions runtime cleanly.";
  } else {
    result.diagnostic_message = "Firefox WebExtension installed cleanly.";
  }

  result.installed = true;
  extensions_[record.id] = std::move(record);
  return result;
}

bool OxygenWebExtensionManager::SetEnabled(std::string_view id, bool enabled) {
  auto it = extensions_.find(std::string(id));
  if (it == extensions_.end()) return false;
  it->second.enabled = enabled;
  return true;
}

bool OxygenWebExtensionManager::SetAllowedInPrivateBrowsing(std::string_view id,
                                                           bool allowed) {
  auto it = extensions_.find(std::string(id));
  if (it == extensions_.end()) return false;
  it->second.allowed_in_private_browsing = allowed;
  return true;
}

bool OxygenWebExtensionManager::SetSiteAccess(
    std::string_view id,
    SiteAccessMode mode,
    std::vector<std::string> allowed_origins) {
  auto it = extensions_.find(std::string(id));
  if (it == extensions_.end()) return false;
  it->second.site_access = mode;
  it->second.allowed_origins = std::move(allowed_origins);
  return true;
}

bool OxygenWebExtensionManager::UninstallExtension(std::string_view id) {
  return extensions_.erase(std::string(id)) > 0;
}

bool OxygenWebExtensionManager::CanAccessHost(std::string_view id,
                                              std::string_view host,
                                              bool is_private_window) const {
  auto it = extensions_.find(std::string(id));
  if (it == extensions_.end()) return false;
  const auto& ext = it->second;
  if (!ext.enabled) return false;
  if (is_private_window && !ext.allowed_in_private_browsing) return false;

  switch (ext.site_access) {
    case SiteAccessMode::kOnClick:
      return false;
    case SiteAccessMode::kOnAllSites:
      return true;
    case SiteAccessMode::kOnSpecificSites:
      return std::find(ext.allowed_origins.begin(), ext.allowed_origins.end(),
                       std::string(host)) != ext.allowed_origins.end();
  }
  return false;
}

std::vector<WebExtensionRecord> OxygenWebExtensionManager::ListExtensions() const {
  std::vector<WebExtensionRecord> out;
  out.reserve(extensions_.size());
  for (const auto& [_, ext] : extensions_) {
    out.push_back(ext);
  }
  return out;
}

}  // namespace oxygen::extensions
