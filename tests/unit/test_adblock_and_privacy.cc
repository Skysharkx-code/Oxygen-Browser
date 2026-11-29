#include <cassert>
#include <iostream>
#include <string>

#include "oxygen/browser/net/adblock_engine.h"
#include "oxygen/browser/privacy/tracker_protection.h"
#include "oxygen/browser/ui/views/oxygen_shields_button.h"

int main() {
  using namespace oxygen::net;
  using namespace oxygen::privacy;
  using namespace oxygen::ui::views;

  AdBlockEngine adblock;
  size_t loaded = adblock.LoadFilterList(
      "! Comment line\n"
      "||doubleclick.net^\n"
      "||analytics.tracker.io^\n"
      "@@||allowed.doubleclick.net^\n"
      "/banner_ad_\n"
      "##.global-ad-slot\n"
      "example.com##.promo-sidebar\n");
  assert(loaded >= 5);
  assert(adblock.rule_count() >= 5);

  // Blocked domain
  auto d1 = adblock.ShouldBlockRequest("https://stats.doubleclick.net/pixel.js", "example.com", true);
  assert(d1 == BlockDecision::kBlockedDomain);
  assert(adblock.blocked_count() == 1);

  // Exception domain
  auto d2 = adblock.ShouldBlockRequest("https://allowed.doubleclick.net/sdk.js", "example.com", true);
  assert(d2 == BlockDecision::kAllowedByException);

  // URL substring pattern
  auto d3 = adblock.ShouldBlockRequest("https://cdn.example.com/assets/banner_ad_728x90.png", "example.com", false);
  assert(d3 == BlockDecision::kBlockedUrlPattern);

  // Cosmetic selectors
  auto selectors = adblock.GetCosmeticSelectors("example.com");
  assert(selectors.size() == 2);

  // Per-site shield toggle via OxygenShieldsController
  OxygenShieldsController shields(adblock);
  auto vm_before = shields.BuildViewModelForDomain("example.com");
  assert(vm_before.is_active == true);

  shields.ToggleSiteShields("example.com");
  auto vm_off = shields.BuildViewModelForDomain("example.com");
  assert(vm_off.is_active == false);

  auto d4 = adblock.ShouldBlockRequest("https://stats.doubleclick.net/pixel.js", "example.com", true);
  assert(d4 == BlockDecision::kDisabledForSite);

  // TrackerProtectionEngine URL parameter stripping & GPC
  TrackerProtectionEngine tracker;
  assert(tracker.ShouldSendGlobalPrivacyControl() == true);
  std::string cleaned = tracker.StripTrackingParameters(
      "https://shop.example.org/item?id=42&utm_source=newsletter&fbclid=xyz123&ref=home");
  assert(cleaned == "https://shop.example.org/item?id=42&ref=home");

  std::cout << "[PASS] test_adblock_and_privacy\n";
  return 0;
}
