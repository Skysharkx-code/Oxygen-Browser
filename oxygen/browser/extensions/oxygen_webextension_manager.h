#ifndef OXYGEN_BROWSER_EXTENSIONS_OXYGEN_WEBEXTENSION_MANAGER_H_
#define OXYGEN_BROWSER_EXTENSIONS_OXYGEN_WEBEXTENSION_MANAGER_H_

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace oxygen::extensions {

enum class ExtensionSourceFormat {
  kFirefoxXpi = 0,
  kUnpackedDir = 1,
  kChromeCrx = 2,
};

enum class SiteAccessMode {
  kOnClick = 0,
  kOnSpecificSites = 1,
  kOnAllSites = 2,
};

struct WebExtensionRecord {
  std::string id;
  std::string name;
  std::string version;
  int manifest_version = 3;  // MV2 и MV3 нативно поддерживаются в Gecko
  ExtensionSourceFormat source_format = ExtensionSourceFormat::kFirefoxXpi;
  bool enabled = true;
  bool allowed_in_private_browsing = false;
  SiteAccessMode site_access = SiteAccessMode::kOnAllSites;
  std::vector<std::string> permissions;
  std::vector<std::string> host_permissions;
  std::vector<std::string> allowed_origins;
};

struct ExtensionInstallResult {
  bool installed = false;
  bool has_chrome_compat_warnings = false;
  std::string diagnostic_message;
  std::vector<std::string> unsupported_chrome_apis;
};

class OxygenWebExtensionManager {
 public:
  OxygenWebExtensionManager() = default;
  ~OxygenWebExtensionManager() = default;

  // Установка расширения WebExtensions (MV2 / MV3) с проверкой совместимости Chrome API
  ExtensionInstallResult InstallExtension(WebExtensionRecord record);

  bool SetEnabled(std::string_view id, bool enabled);
  bool SetAllowedInPrivateBrowsing(std::string_view id, bool allowed);
  bool SetSiteAccess(std::string_view id,
                     SiteAccessMode mode,
                     std::vector<std::string> allowed_origins = {});
  bool UninstallExtension(std::string_view id);

  bool CanAccessHost(std::string_view id,
                     std::string_view host,
                     bool is_private_window) const;

  std::vector<WebExtensionRecord> ListExtensions() const;

 private:
  static std::vector<std::string> DetectUnsupportedChromeApis(
      const std::vector<std::string>& permissions);

  std::unordered_map<std::string, WebExtensionRecord> extensions_;
};

}  // namespace oxygen::extensions

#endif  // OXYGEN_BROWSER_EXTENSIONS_OXYGEN_WEBEXTENSION_MANAGER_H_
