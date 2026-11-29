#include <cassert>
#include <iostream>

#include "oxygen/browser/extensions/oxygen_webextension_manager.h"
#include "oxygen/browser/themes/oxygen_theme_provider.h"
#include "oxygen/browser/wallpapers/wallpaper_manager.h"

int main() {
  using namespace oxygen::wallpapers;
  using namespace oxygen::themes;
  using namespace oxygen::extensions;

  // 1. Wallpaper Manager (Local-only privacy guarantee & playback policy)
  WallpaperManager wp;
  assert(!wp.SetLocalWallpaper("https://evil.tracker.com/bg.mp4"));
  assert(wp.SetLocalWallpaper("/home/user/Pictures/nebula.mp4"));
  assert(wp.config().media_type == WallpaperMediaType::kMp4);

  wp.UpdateVisualSettings(WallpaperFitMode::kCover, WallpaperPosition::kCenter, 1.5, 0.35, 12);
  wp.SetPlaybackPolicy(true, true, true, 30);
  assert(wp.ShouldPlayAnimation(true, false, false) == true);
  assert(wp.ShouldPlayAnimation(false, false, false) == false);  // hidden tab pauses video
  assert(wp.ShouldPlayAnimation(true, true, false) == false);   // battery saver pauses video
  assert(wp.ShouldPlayAnimation(true, false, true) == false);   // reduced motion pauses video

  // 2. Theme Provider & Per-site Force Dark Mode
  OxygenThemeProvider themes;
  PersonalizationConfig cfg;
  cfg.theme_mode = ThemeMode::kAmoledBlack;
  cfg.force_dark_policy = ForceDarkModePolicy::kEnabledLab;
  themes.SetConfig(cfg);

  auto palette = themes.ResolvePalette(true);
  assert(palette.background_primary == 0xFF000000);
  assert(themes.ShouldApplyForceDarkForHost("news.example.com") == true);

  themes.SetForceDarkSiteOverride("news.example.com", false);
  assert(themes.ShouldApplyForceDarkForHost("news.example.com") == false);

  // 3. WebExtensions Manager (MV2 + MV3 + Private Browsing & Site Access)
  OxygenWebExtensionManager ext_mgr;
  WebExtensionRecord ubo;
  ubo.id = "uBlock0@raymondhill.net";
  ubo.name = "uBlock Origin";
  ubo.version = "1.61.2";
  ubo.manifest_version = 2;
  ubo.source_format = ExtensionSourceFormat::kFirefoxXpi;
  ubo.allowed_in_private_browsing = true;
  ubo.site_access = SiteAccessMode::kOnAllSites;

  auto res1 = ext_mgr.InstallExtension(ubo);
  assert(res1.installed);
  assert(!res1.has_chrome_compat_warnings);
  assert(ext_mgr.CanAccessHost("uBlock0@raymondhill.net", "example.com", true) == true);

  WebExtensionRecord crx_ext;
  crx_ext.id = "chrome-only@example.com";
  crx_ext.name = "Chrome Helper";
  crx_ext.version = "2.0.0";
  crx_ext.manifest_version = 3;
  crx_ext.source_format = ExtensionSourceFormat::kChromeCrx;
  crx_ext.permissions = {"storage", "offscreen"};
  crx_ext.site_access = SiteAccessMode::kOnSpecificSites;
  crx_ext.allowed_origins = {"docs.example.com"};

  auto res2 = ext_mgr.InstallExtension(crx_ext);
  assert(res2.installed);
  assert(res2.has_chrome_compat_warnings);
  assert(ext_mgr.CanAccessHost("chrome-only@example.com", "docs.example.com", false) == true);
  assert(ext_mgr.CanAccessHost("chrome-only@example.com", "other.example.com", false) == false);
  assert(ext_mgr.CanAccessHost("chrome-only@example.com", "docs.example.com", true) == false);

  std::cout << "[PASS] test_wallpapers_themes_extensions\n";
  return 0;
}
