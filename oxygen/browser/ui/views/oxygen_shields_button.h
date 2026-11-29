#ifndef OXYGEN_BROWSER_UI_VIEWS_OXYGEN_SHIELDS_BUTTON_H_
#define OXYGEN_BROWSER_UI_VIEWS_OXYGEN_SHIELDS_BUTTON_H_

#include <cstdint>
#include <string>
#include <string_view>

#include "oxygen/browser/net/adblock_engine.h"

namespace oxygen::ui::views {

struct ShieldsBadgeViewModel {
  bool is_active = true;
  std::string badge_text;
  uint32_t badge_accent_color = 0xFF10B981;
  std::string site_domain;
};

class OxygenShieldsController {
 public:
  explicit OxygenShieldsController(net::AdBlockEngine& adblock);

  ShieldsBadgeViewModel BuildViewModelForDomain(std::string_view domain) const;
  void ToggleSiteShields(const std::string& domain);

 private:
  net::AdBlockEngine& adblock_;
};

}  // namespace oxygen::ui::views

#endif  // OXYGEN_BROWSER_UI_VIEWS_OXYGEN_SHIELDS_BUTTON_H_
