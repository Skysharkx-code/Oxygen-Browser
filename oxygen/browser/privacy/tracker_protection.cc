#include "oxygen/browser/privacy/tracker_protection.h"

#include <algorithm>
#include <cctype>
#include <vector>

namespace oxygen::privacy {

TrackerProtectionEngine::TrackerProtectionEngine() {
  tracking_params_ = {
      "utm_source", "utm_medium", "utm_campaign", "utm_term", "utm_content",
      "utm_id",     "fbclid",     "gclid",        "dclid",    "msclkid",
      "yclid",      "mc_cid",     "mc_eid",       "_hsenc",   "_hsmi",
      "igshid",     "ref_src",    "ref_url",      "vero_id"};
}

std::string TrackerProtectionEngine::StripTrackingParameters(std::string_view url) const {
  size_t q_pos = url.find('?');
  if (q_pos == std::string_view::npos) return std::string(url);

  size_t hash_pos = url.find('#', q_pos);
  std::string_view base = url.substr(0, q_pos);
  std::string_view query = (hash_pos == std::string_view::npos)
                               ? url.substr(q_pos + 1)
                               : url.substr(q_pos + 1, hash_pos - (q_pos + 1));
  std::string_view fragment =
      (hash_pos == std::string_view::npos) ? std::string_view{} : url.substr(hash_pos);

  std::vector<std::string> kept_params;
  size_t start = 0;
  while (start <= query.size()) {
    size_t amp = query.find('&', start);
    std::string_view pair = (amp == std::string_view::npos)
                                ? query.substr(start)
                                : query.substr(start, amp - start);
    if (!pair.empty()) {
      size_t eq = pair.find('=');
      std::string key(eq == std::string_view::npos ? pair : pair.substr(0, eq));
      std::string lower_key = key;
      std::transform(lower_key.begin(), lower_key.end(), lower_key.begin(),
                     [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
      if (tracking_params_.find(lower_key) == tracking_params_.end()) {
        kept_params.emplace_back(pair);
      }
    }
    if (amp == std::string_view::npos) break;
    start = amp + 1;
  }

  std::string cleaned(base);
  if (!kept_params.empty()) {
    cleaned.push_back('?');
    for (size_t i = 0; i < kept_params.size(); ++i) {
      if (i > 0) cleaned.push_back('&');
      cleaned += kept_params[i];
    }
  }
  cleaned.append(fragment);
  return cleaned;
}

}  // namespace oxygen::privacy
