#include "oxygen/browser/net/oxygen_necko_channel_observer.h"

namespace oxygen::net {

namespace {
constexpr uint32_t kNsErrorAbort = 0x80004004u;
}  // namespace

OxygenNeckoChannelObserver::OxygenNeckoChannelObserver(
    AdBlockEngine& adblock,
    privacy::TrackerProtectionEngine& tracker,
    security::OxygenSecurityManager& security)
    : adblock_(adblock), tracker_(tracker), security_(security) {}

NeckoChannelDecision OxygenNeckoChannelObserver::OnModifyRequest(
    std::string_view channel_uri,
    std::string_view top_level_domain,
    bool is_third_party,
    bool is_top_level_document) const {
  NeckoChannelDecision decision;
  decision.redirect_to_url = std::string(channel_uri);

  // 1. Блокировка рекламы и известных трекеров (EasyList + EasyPrivacy)
  decision.adblock_decision =
      adblock_.ShouldBlockRequest(channel_uri, top_level_domain, is_third_party);
  if (decision.adblock_decision == BlockDecision::kBlockedDomain ||
      decision.adblock_decision == BlockDecision::kBlockedUrlPattern) {
    decision.cancel_channel = true;
    decision.nsresult_abort_code = kNsErrorAbort;
    return decision;
  }

  // 2. HTTPS-First для навигации верхнего уровня (совместно с dom.security.https_first)
  if (is_top_level_document) {
    decision.redirect_to_url = security_.UpgradeUrlToHttpsIfNeeded(decision.redirect_to_url);
  }

  // 3. Очистка URL от трекинговых query-параметров (utm_*, fbclid, gclid, yclid)
  auto site_cfg = adblock_.GetSiteConfig(top_level_domain);
  if (site_cfg.tracker_protection_enabled) {
    decision.redirect_to_url = tracker_.StripTrackingParameters(decision.redirect_to_url);
  }

  // 4. Заголовок Global Privacy Control (Sec-GPC: 1)
  if (tracker_.ShouldSendGlobalPrivacyControl()) {
    decision.request_headers.emplace_back("Sec-GPC", "1");
  }

  return decision;
}

}  // namespace oxygen::net
