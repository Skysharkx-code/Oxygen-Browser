#include "oxygen/browser/performance/memory_saver.h"

namespace oxygen::performance {

MemorySaverManager::MemorySaverManager(PerformanceProfile profile) : profile_(profile) {}

void MemorySaverManager::EvaluateTabs(std::vector<TabRuntimeInfo>& tabs) const {
  uint64_t freeze_threshold_sec = 300;
  uint64_t discard_threshold_sec = 1800;

  switch (profile_) {
    case PerformanceProfile::kPerformance:
      freeze_threshold_sec = 1800;
      discard_threshold_sec = 7200;
      break;
    case PerformanceProfile::kBalanced:
      freeze_threshold_sec = 300;
      discard_threshold_sec = 1800;
      break;
    case PerformanceProfile::kMemorySaver:
      freeze_threshold_sec = 120;
      discard_threshold_sec = 600;
      break;
    case PerformanceProfile::kLowMemoryMode:
      freeze_threshold_sec = 60;
      discard_threshold_sec = 180;
      break;
  }

  for (auto& tab : tabs) {
    if (tab.is_active) {
      tab.state = TabPowerState::kActive;
      continue;
    }
    if (tab.is_pinned || tab.is_playing_audio || tab.has_unsaved_form) {
      tab.state = TabPowerState::kBackgroundThrottled;
      continue;
    }
    if (tab.idle_seconds >= discard_threshold_sec) {
      tab.state = TabPowerState::kDiscarded;
    } else if (tab.idle_seconds >= freeze_threshold_sec) {
      tab.state = TabPowerState::kFrozen;
    } else {
      tab.state = TabPowerState::kBackgroundThrottled;
    }
  }
}

size_t MemorySaverManager::GetRecommendedCacheSizeMb() const {
  switch (profile_) {
    case PerformanceProfile::kPerformance: return 512;
    case PerformanceProfile::kBalanced: return 256;
    case PerformanceProfile::kMemorySaver: return 128;
    case PerformanceProfile::kLowMemoryMode: return 64;
  }
  return 256;
}

}  // namespace oxygen::performance
