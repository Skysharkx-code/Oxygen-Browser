#include "oxygen/browser/ui/views/oxygen_shields_button.h"

namespace oxygen::ui::views {

OxygenShieldsController::OxygenShieldsController(net::AdBlockEngine& adblock)
    : adblock_(adblock) {}

ShieldsBadgeViewModel OxygenShieldsController::BuildViewModelForDomain(
    std::string_view domain) const {
  ShieldsBadgeViewModel vm;
  vm.site_domain = std::string(domain);
  auto cfg = adblock_.GetSiteConfig(domain);
  vm.is_active = adblock_.IsGlobalEnabled() && cfg.adblock_enabled;
  vm.badge_accent_color = vm.is_active ? 0xFF10B981 : 0xFF64748B;

  uint64_t count = adblock_.blocked_count();
  if (count == 0) {
    vm.badge_text = "";
  } else if (count > 99) {
    vm.badge_text = "99+";
  } else {
    vm.badge_text = std::to_string(count);
  }
  return vm;
}

void OxygenShieldsController::ToggleSiteShields(const std::string& domain) {
  auto cfg = adblock_.GetSiteConfig(domain);
  cfg.adblock_enabled = !cfg.adblock_enabled;
  cfg.tracker_protection_enabled = cfg.adblock_enabled;
  adblock_.SetSiteConfig(domain, cfg);
}

}  // namespace oxygen::ui::views
