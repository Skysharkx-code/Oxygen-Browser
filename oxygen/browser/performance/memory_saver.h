#ifndef OXYGEN_BROWSER_PERFORMANCE_MEMORY_SAVER_H_
#define OXYGEN_BROWSER_PERFORMANCE_MEMORY_SAVER_H_

#include <cstdint>
#include <string>
#include <vector>

namespace oxygen::performance {

enum class PerformanceProfile {
  kPerformance = 0,
  kBalanced = 1,
  kMemorySaver = 2,
  kLowMemoryMode = 3
};

enum class TabPowerState {
  kActive = 0,
  kBackgroundThrottled = 1,
  kFrozen = 2,
  kDiscarded = 3
};

struct TabRuntimeInfo {
  int32_t tab_id = 0;
  std::string url;
  bool is_active = false;
  bool is_pinned = false;
  bool is_playing_audio = false;
  bool has_unsaved_form = false;
  uint64_t idle_seconds = 0;
  size_t working_set_kb = 0;
  TabPowerState state = TabPowerState::kActive;
};

class MemorySaverManager {
 public:
  explicit MemorySaverManager(PerformanceProfile profile = PerformanceProfile::kBalanced);
  void SetProfile(PerformanceProfile profile) { profile_ = profile; }
  PerformanceProfile profile() const { return profile_; }
  void EvaluateTabs(std::vector<TabRuntimeInfo>& tabs) const;
  size_t GetRecommendedCacheSizeMb() const;

 private:
  PerformanceProfile profile_;
};

}  // namespace oxygen::performance

#endif  // OXYGEN_BROWSER_PERFORMANCE_MEMORY_SAVER_H_
