#ifndef OXYGEN_BROWSER_WALLPAPERS_WALLPAPER_MANAGER_H_
#define OXYGEN_BROWSER_WALLPAPERS_WALLPAPER_MANAGER_H_

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>

namespace oxygen::wallpapers {

enum class WallpaperMediaType {
  kNone = 0,
  kPng = 1,
  kJpg = 2,
  kGif = 3,
  kMp4 = 4
};

enum class WallpaperFitMode {
  kCover = 0,
  kContain = 1,
  kStretch = 2,
  kCenter = 3
};

enum class WallpaperPosition {
  kCenter = 0,
  kTop = 1,
  kBottom = 2,
  kLeft = 3,
  kRight = 4
};

struct WallpaperConfig {
  std::string local_file_path;
  WallpaperMediaType media_type = WallpaperMediaType::kNone;
  WallpaperFitMode fit_mode = WallpaperFitMode::kCover;
  WallpaperPosition position = WallpaperPosition::kCenter;
  double scale = 1.0;        // 0.5 .. 3.0
  double dim_opacity = 0.25; // 0.0 .. 0.9
  int blur_radius_px = 0;    // 0 .. 40
  bool animation_enabled = true;
  bool pause_on_battery_saver = true;
  bool respect_reduced_motion = true;
  int max_video_fps = 30;
};

class WallpaperManager {
 public:
  WallpaperManager() = default;

  // Устанавливает локальные обои (отклоняет удалённые URL для защиты приватности)
  bool SetLocalWallpaper(std::string_view file_path);
  void RemoveWallpaper();

  void UpdateVisualSettings(WallpaperFitMode fit,
                            WallpaperPosition pos,
                            double scale,
                            double dim_opacity,
                            int blur_radius_px);

  void SetPlaybackPolicy(bool animation_enabled,
                         bool pause_on_battery_saver,
                         bool respect_reduced_motion,
                         int max_video_fps = 30);

  // Определяет, должно ли воспроизводиться GIF/MP4 прямо сейчас
  bool ShouldPlayAnimation(bool tab_is_visible,
                           bool system_battery_saver,
                           bool system_reduced_motion) const;

  const WallpaperConfig& config() const { return config_; }
  static WallpaperMediaType DetectMediaType(std::string_view file_path);

 private:
  WallpaperConfig config_;
};

}  // namespace oxygen::wallpapers

#endif  // OXYGEN_BROWSER_WALLPAPERS_WALLPAPER_MANAGER_H_
