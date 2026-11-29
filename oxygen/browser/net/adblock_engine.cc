#include "oxygen/browser/net/adblock_engine.h"

#include <algorithm>
#include <cctype>
#include <mutex>
#include <sstream>

namespace oxygen::net {

AdBlockEngine::AdBlockEngine() = default;

std::string AdBlockEngine::NormalizeDomain(std::string_view domain) {
  std::string out(domain);
  std::transform(out.begin(), out.end(), out.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  while (!out.empty() && out.back() == '.') out.pop_back();
  return out;
}

std::string AdBlockEngine::ExtractHost(std::string_view url) {
  size_t scheme_pos = url.find("://");
  size_t start = (scheme_pos == std::string_view::npos) ? 0 : scheme_pos + 3;
  size_t end = url.find_first_of("/:?#", start);
  std::string_view host_port =
      (end == std::string_view::npos) ? url.substr(start) : url.substr(start, end - start);
  size_t at_pos = host_port.find('@');
  if (at_pos != std::string_view::npos) host_port = host_port.substr(at_pos + 1);
  size_t colon_pos = host_port.find(':');
  if (colon_pos != std::string_view::npos) host_port = host_port.substr(0, colon_pos);
  return NormalizeDomain(host_port);
}

size_t AdBlockEngine::LoadFilterList(std::string_view raw_rules) {
  std::unique_lock lock(mutex_);
  size_t loaded = 0;
  std::string line;
  std::istringstream stream{std::string(raw_rules)};

  while (std::getline(stream, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty() || line[0] == '!' || line[0] == '[') continue;

    size_t cosmetic_pos = line.find("##");
    if (cosmetic_pos != std::string::npos) {
      std::string domains_part = line.substr(0, cosmetic_pos);
      std::string selector = line.substr(cosmetic_pos + 2);
      if (selector.empty()) continue;
      if (domains_part.empty()) {
        global_cosmetic_selectors_.push_back(std::move(selector));
      } else {
        std::istringstream dstream(domains_part);
        std::string dom;
        while (std::getline(dstream, dom, ',')) {
          if (!dom.empty() && dom[0] != '~') {
            domain_cosmetic_selectors_[NormalizeDomain(dom)].push_back(selector);
          }
        }
      }
      ++loaded;
      continue;
    }

    if (line.rfind("@@||", 0) == 0) {
      std::string dom = line.substr(4);
      size_t caret = dom.find_first_of("^/$");
      if (caret != std::string::npos) dom.resize(caret);
      if (!dom.empty()) {
        exception_domains_.insert(NormalizeDomain(dom));
        ++loaded;
      }
      continue;
    }

    if (line.rfind("||", 0) == 0) {
      std::string dom = line.substr(2);
      size_t caret = dom.find_first_of("^/$");
      if (caret != std::string::npos) dom.resize(caret);
      if (!dom.empty()) {
        blocked_domains_.insert(NormalizeDomain(dom));
        ++loaded;
      }
      continue;
    }

    if (line.size() >= 4 && line.find('$') == std::string::npos) {
      url_substrings_.push_back(line);
      ++loaded;
    }
  }
  return loaded;
}

bool AdBlockEngine::MatchesDomainSet(
    std::string_view host,
    const std::unordered_set<std::string>& set) const {
  std::string current(host);
  while (!current.empty()) {
    if (set.find(current) != set.end()) return true;
    size_t dot = current.find('.');
    if (dot == std::string::npos) break;
    current.erase(0, dot + 1);
  }
  return false;
}

BlockDecision AdBlockEngine::ShouldBlockRequest(std::string_view request_url,
                                                std::string_view first_party_domain,
                                                bool is_third_party) const {
  if (!global_enabled_.load(std::memory_order_relaxed)) {
    return BlockDecision::kDisabledForSite;
  }

  std::shared_lock lock(mutex_);
  std::string fp = NormalizeDomain(first_party_domain);
  auto it = site_overrides_.find(fp);
  if (it != site_overrides_.end() && !it->second.adblock_enabled) {
    return BlockDecision::kDisabledForSite;
  }

  std::string req_host = ExtractHost(request_url);
  if (req_host.empty()) return BlockDecision::kAllow;

  if (MatchesDomainSet(req_host, exception_domains_)) {
    return BlockDecision::kAllowedByException;
  }

  if (MatchesDomainSet(req_host, blocked_domains_)) {
    blocked_count_.fetch_add(1, std::memory_order_relaxed);
    return BlockDecision::kBlockedDomain;
  }

  if (is_third_party) {
    for (const auto& pattern : url_substrings_) {
      if (request_url.find(pattern) != std::string_view::npos) {
        blocked_count_.fetch_add(1, std::memory_order_relaxed);
        return BlockDecision::kBlockedUrlPattern;
      }
    }
  }
  return BlockDecision::kAllow;
}

std::vector<std::string> AdBlockEngine::GetCosmeticSelectors(std::string_view domain) const {
  std::shared_lock lock(mutex_);
  std::vector<std::string> result = global_cosmetic_selectors_;
  auto it = domain_cosmetic_selectors_.find(NormalizeDomain(domain));
  if (it != domain_cosmetic_selectors_.end()) {
    result.insert(result.end(), it->second.begin(), it->second.end());
  }
  return result;
}

void AdBlockEngine::SetSiteConfig(const std::string& domain, const SiteShieldConfig& config) {
  std::unique_lock lock(mutex_);
  site_overrides_[NormalizeDomain(domain)] = config;
}

SiteShieldConfig AdBlockEngine::GetSiteConfig(std::string_view domain) const {
  std::shared_lock lock(mutex_);
  auto it = site_overrides_.find(NormalizeDomain(domain));
  return (it != site_overrides_.end()) ? it->second : SiteShieldConfig{};
}

void AdBlockEngine::SetGlobalEnabled(bool enabled) {
  global_enabled_.store(enabled, std::memory_order_relaxed);
}

bool AdBlockEngine::IsGlobalEnabled() const {
  return global_enabled_.load(std::memory_order_relaxed);
}

size_t AdBlockEngine::rule_count() const {
  std::shared_lock lock(mutex_);
  return blocked_domains_.size() + exception_domains_.size() +
         url_substrings_.size() + global_cosmetic_selectors_.size();
}

}  // namespace oxygen::net
