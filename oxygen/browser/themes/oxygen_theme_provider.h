#ifndef OXYGEN_BROWSER_THEMES_OXYGEN_THEME_PROVIDER_H_
#define OXYGEN_BROWSER_THEMES_OXYGEN_THEME_PROVIDER_H_

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

namespace oxygen::themes {

enum class ThemeMode {
  kLight = 0,
  kDark = 1,
  kAmoledBlack = 2,
  kSystem = 3
};

enum class ForceDarkModePolicy {
  kDisabled = 0,
  kEnabledAuto = 1,
  kEnabledHsl = 2,
  kEnabledLab = 3
};

enum class TabAppearance {
  kRounded = 0,
  kCompact = 1,
  kFloating = 2
};

struct ThemePalette {
  uint32_t background_primary = 0xFF0F172A;
  uint32_t background_secondary = 0xFF18181B;
  uint32_t toolbar_surface = 0xFF1E293B;
  uint32_t text_primary = 0xFFF8FAFC;
  uint32_t text_secondary = 0xFF94A3B8;
  uint32_t accent_primary = 0xFF10B981;
  uint32_t accent_secondary = 0xFF06B6D4;
};

struct PersonalizationConfig {
  ThemeMode theme_mode = ThemeMode::kDark;
  ForceDarkModePolicy force_dark_policy = ForceDarkModePolicy::kDisabled;
  TabAppearance tab_appearance = TabAppearance::kRounded;
  uint32_t accent_color = 0xFF10B981;   // Emerald Green
  uint32_t interface_tint = 0xFF0F172A; // Deep Blue
  bool window_transparency_enabled = true;
  bool show_home_button = true;
  bool show_bookmarks_bar = true;
  bool show_shields_badge = true;
};

class OxygenThemeProvider {
 public:
  OxygenThemeProvider() = default;

  void SetConfig(const PersonalizationConfig& config) { config_ = config; }
  const PersonalizationConfig& config() const { return config_; }

  ThemePalette ResolvePalette(bool os_prefers_dark = true) const;

  // Per-site Force Dark Mode control (allows disabling Force Dark on specific sites)
  void SetForceDarkSiteOverride(std::string_view host, bool enabled);
  void ClearForceDarkSiteOverride(std::string_view host);
  bool ShouldApplyForceDarkForHost(std::string_view host, bool os_prefers_dark = true) const;

 private:
  static std::string NormalizeHost(std::string_view host);

  PersonalizationConfig config_;
  std::unordered_map<std::string, bool> force_dark_site_overrides_;
};

}  // namespace oxygen::themes

#endif  // OXYGEN_BROWSER_THEMES_OXYGEN_THEME_PROVIDER_H_
