#include "oxygen/browser/themes/oxygen_theme_provider.h"

#include <algorithm>
#include <cctype>

namespace oxygen::themes {

std::string OxygenThemeProvider::NormalizeHost(std::string_view host) {
  std::string out(host);
  std::transform(out.begin(), out.end(), out.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return out;
}

ThemePalette OxygenThemeProvider::ResolvePalette(bool os_prefers_dark) const {
  ThemeMode effective = config_.theme_mode;
  if (effective == ThemeMode::kSystem) {
    effective = os_prefers_dark ? ThemeMode::kDark : ThemeMode::kLight;
  }

  ThemePalette p;
  p.accent_primary = config_.accent_color;
  p.accent_secondary = 0xFF06B6D4;  // Cyan

  switch (effective) {
    case ThemeMode::kLight:
      p.background_primary = 0xFFF8FAFC;
      p.background_secondary = 0xFFFFFFFF;
      p.toolbar_surface = 0xFFE2E8F0;
      p.text_primary = 0xFF0F172A;
      p.text_secondary = 0xFF475569;
      break;
    case ThemeMode::kDark:
      p.background_primary = config_.interface_tint;
      p.background_secondary = 0xFF18181B;  // Graphite
      p.toolbar_surface = 0xFF1E293B;
      p.text_primary = 0xFFF8FAFC;
      p.text_secondary = 0xFF94A3B8;
      break;
    case ThemeMode::kAmoledBlack:
      p.background_primary = 0xFF000000;  // True AMOLED Black
      p.background_secondary = 0xFF000000;
      p.toolbar_surface = 0xFF09090B;
      p.text_primary = 0xFFFFFFFF;
      p.text_secondary = 0xFFA1A1AA;
      break;
    case ThemeMode::kSystem:
      break;
  }
  return p;
}

void OxygenThemeProvider::SetForceDarkSiteOverride(std::string_view host, bool enabled) {
  force_dark_site_overrides_[NormalizeHost(host)] = enabled;
}

void OxygenThemeProvider::ClearForceDarkSiteOverride(std::string_view host) {
  force_dark_site_overrides_.erase(NormalizeHost(host));
}

bool OxygenThemeProvider::ShouldApplyForceDarkForHost(std::string_view host,
                                                       bool os_prefers_dark) const {
  auto it = force_dark_site_overrides_.find(NormalizeHost(host));
  if (it != force_dark_site_overrides_.end()) {
    return it->second;
  }
  if (config_.force_dark_policy == ForceDarkModePolicy::kDisabled) {
    return false;
  }
  if (config_.force_dark_policy == ForceDarkModePolicy::kEnabledAuto) {
    if (config_.theme_mode == ThemeMode::kLight) return false;
    if (config_.theme_mode == ThemeMode::kSystem && !os_prefers_dark) return false;
  }
  return true;
}

}  // namespace oxygen::themes
