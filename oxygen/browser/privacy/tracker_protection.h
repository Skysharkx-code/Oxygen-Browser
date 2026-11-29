#ifndef OXYGEN_BROWSER_PRIVACY_TRACKER_PROTECTION_H_
#define OXYGEN_BROWSER_PRIVACY_TRACKER_PROTECTION_H_

#include <string>
#include <string_view>
#include <unordered_set>

namespace oxygen::privacy {

class TrackerProtectionEngine {
 public:
  TrackerProtectionEngine();
  std::string StripTrackingParameters(std::string_view url) const;
  bool ShouldSendGlobalPrivacyControl() const { return gpc_enabled_; }
  void SetGlobalPrivacyControl(bool enabled) { gpc_enabled_ = enabled; }

 private:
  bool gpc_enabled_ = true;
  std::unordered_set<std::string> tracking_params_;
};

}  // namespace oxygen::privacy

#endif  // OXYGEN_BROWSER_PRIVACY_TRACKER_PROTECTION_H_
