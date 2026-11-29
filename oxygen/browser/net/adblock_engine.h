#ifndef OXYGEN_BROWSER_NET_ADBLOCK_ENGINE_H_
#define OXYGEN_BROWSER_NET_ADBLOCK_ENGINE_H_

#include <atomic>
#include <cstdint>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace oxygen::net {

enum class BlockDecision {
  kAllow = 0,
  kBlockedDomain = 1,
  kBlockedUrlPattern = 2,
  kAllowedByException = 3,
  kDisabledForSite = 4
};

struct SiteShieldConfig {
  bool adblock_enabled = true;
  bool tracker_protection_enabled = true;
  bool force_dark_mode = false;
  bool block_third_party_cookies = true;
};

class AdBlockEngine {
 public:
  AdBlockEngine();
  ~AdBlockEngine() = default;

  size_t LoadFilterList(std::string_view raw_rules);
  BlockDecision ShouldBlockRequest(std::string_view request_url,
                                   std::string_view first_party_domain,
                                   bool is_third_party) const;
  std::vector<std::string> GetCosmeticSelectors(std::string_view domain) const;

  void SetSiteConfig(const std::string& domain, const SiteShieldConfig& config);
  SiteShieldConfig GetSiteConfig(std::string_view domain) const;
  void SetGlobalEnabled(bool enabled);
  bool IsGlobalEnabled() const;

  uint64_t blocked_count() const { return blocked_count_.load(std::memory_order_relaxed); }
  size_t rule_count() const;

 private:
  static std::string ExtractHost(std::string_view url);
  static std::string NormalizeDomain(std::string_view domain);
  bool MatchesDomainSet(std::string_view host,
                        const std::unordered_set<std::string>& set) const;

  mutable std::shared_mutex mutex_;
  std::atomic<bool> global_enabled_{true};
  mutable std::atomic<uint64_t> blocked_count_{0};

  std::unordered_set<std::string> blocked_domains_;
  std::unordered_set<std::string> exception_domains_;
  std::vector<std::string> url_substrings_;
  std::vector<std::string> global_cosmetic_selectors_;
  std::unordered_map<std::string, std::vector<std::string>> domain_cosmetic_selectors_;
  std::unordered_map<std::string, SiteShieldConfig> site_overrides_;
};

}  // namespace oxygen::net

#endif  // OXYGEN_BROWSER_NET_ADBLOCK_ENGINE_H_
