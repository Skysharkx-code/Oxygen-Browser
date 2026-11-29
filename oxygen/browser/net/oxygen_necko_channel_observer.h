#ifndef OXYGEN_BROWSER_NET_OXYGEN_NECKO_CHANNEL_OBSERVER_H_
#define OXYGEN_BROWSER_NET_OXYGEN_NECKO_CHANNEL_OBSERVER_H_

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "oxygen/browser/net/adblock_engine.h"
#include "oxygen/browser/privacy/tracker_protection.h"
#include "oxygen/browser/security/oxygen_security.h"

namespace oxygen::net {

struct NeckoChannelDecision {
  bool cancel_channel = false;
  uint32_t nsresult_abort_code = 0;  // NS_ERROR_ABORT = 0x80004004
  std::string redirect_to_url;
  std::vector<std::pair<std::string, std::string>> request_headers;
  BlockDecision adblock_decision = BlockDecision::kAllow;
};

// Интеграционный слой с Mozilla Necko (http-on-modify-request / nsIHttpChannel)
class OxygenNeckoChannelObserver {
 public:
  OxygenNeckoChannelObserver(AdBlockEngine& adblock,
                             privacy::TrackerProtectionEngine& tracker,
                             security::OxygenSecurityManager& security);

  NeckoChannelDecision OnModifyRequest(std::string_view channel_uri,
                                       std::string_view top_level_domain,
                                       bool is_third_party,
                                       bool is_top_level_document) const;

 private:
  AdBlockEngine& adblock_;
  privacy::TrackerProtectionEngine& tracker_;
  security::OxygenSecurityManager& security_;
};

}  // namespace oxygen::net

#endif  // OXYGEN_BROWSER_NET_OXYGEN_NECKO_CHANNEL_OBSERVER_H_
