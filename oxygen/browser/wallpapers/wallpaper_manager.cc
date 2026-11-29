#include "oxygen/browser/wallpapers/wallpaper_manager.h"

#include <cctype>

namespace oxygen::wallpapers {

WallpaperMediaType WallpaperManager::DetectMediaType(std::string_view file_path) {
  size_t dot = file_path.rfind('.');
  if (dot == std::string_view::npos) return WallpaperMediaType::kNone;

  std::string ext(file_path.substr(dot));
  std::transform(ext.begin(), ext.end(), ext.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

  if (ext == ".png") return WallpaperMediaType::kPng;
  if (ext == ".jpg" || ext == ".jpeg") return WallpaperMediaType::kJpg;
  if (ext == ".gif") return WallpaperMediaType::kGif;
  if (ext == ".mp4") return WallpaperMediaType::kMp4;
  return WallpaperMediaType::kNone;
}

bool WallpaperManager::SetLocalWallpaper(std::string_view file_path) {
  // Запрет несанкционированных сетевых URL — только локальные файлы пользователя
  if (file_path.rfind("http://", 0) == 0 || file_path.rfind("https://", 0) == 0) {
    return false;
  }
  WallpaperMediaType type = DetectMediaType(file_path);
  if (type == WallpaperMediaType::kNone) return false;

  config_.local_file_path = std::string(file_path);
  config_.media_type = type;
  return true;
}

void WallpaperManager::RemoveWallpaper() {
  config_.local_file_path.clear();
  config_.media_type = WallpaperMediaType::kNone;
}

void WallpaperManager::UpdateVisualSettings(WallpaperFitMode fit,
                                            WallpaperPosition pos,
                                            double scale,
                                            double dim_opacity,
                                            int blur_radius_px) {
  config_.fit_mode = fit;
  config_.position = pos;
  config_.scale = std::clamp(scale, 0.5, 3.0);
  config_.dim_opacity = std::clamp(dim_opacity, 0.0, 0.9);
  config_.blur_radius_px = std::clamp(blur_radius_px, 0, 40);
}

void WallpaperManager::SetPlaybackPolicy(bool animation_enabled,
                                         bool pause_on_battery_saver,
                                         bool respect_reduced_motion,
                                         int max_video_fps) {
  config_.animation_enabled = animation_enabled;
  config_.pause_on_battery_saver = pause_on_battery_saver;
  config_.respect_reduced_motion = respect_reduced_motion;
  config_.max_video_fps = std::clamp(max_video_fps, 10, 60);
}

bool WallpaperManager::ShouldPlayAnimation(bool tab_is_visible,
                                           bool system_battery_saver,
                                           bool system_reduced_motion) const {
  if (config_.media_type != WallpaperMediaType::kGif &&
      config_.media_type != WallpaperMediaType::kMp4) {
    return false;
  }
  if (!config_.animation_enabled || !tab_is_visible) return false;
  if (config_.pause_on_battery_saver && system_battery_saver) return false;
  if (config_.respect_reduced_motion && system_reduced_motion) return false;
  return true;
}

}  // namespace oxygen::wallpapers
