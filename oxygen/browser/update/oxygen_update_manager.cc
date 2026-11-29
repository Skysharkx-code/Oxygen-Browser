#include "oxygen/browser/update/oxygen_update_manager.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>

namespace oxygen::update {

OxygenUpdateManager::OxygenUpdateManager() = default;

std::string OxygenUpdateManager::GetUpdateManifestEndpoint() const {
  if (channel_ == UpdateChannel::kBeta) {
    return "https://updates.oxygenbrowser.org/v1/beta/manifest.json";
  }
  return "https://updates.oxygenbrowser.org/v1/stable/manifest.json";
}

int OxygenUpdateManager::CompareSemver(std::string_view a, std::string_view b) {
  auto parse = [](std::string_view v) {
    std::array<int, 3> parts{0, 0, 0};
    size_t idx = 0;
    size_t start = 0;
    while (start < v.size() && idx < 3) {
      size_t dot = v.find('.', start);
      std::string_view token =
          (dot == std::string_view::npos) ? v.substr(start) : v.substr(start, dot - start);
      int val = 0;
      std::from_chars(token.data(), token.data() + token.size(), val);
      parts[idx++] = val;
      if (dot == std::string_view::npos) break;
      start = dot + 1;
    }
    return parts;
  };
  auto pa = parse(a);
  auto pb = parse(b);
  for (size_t i = 0; i < 3; ++i) {
    if (pa[i] < pb[i]) return -1;
    if (pa[i] > pb[i]) return 1;
  }
  return 0;
}

UpdateCheckResult OxygenUpdateManager::EvaluateRelease(
    const ReleaseMetadata& remote_release,
    std::string_view downloaded_sha256_hex) const {
  UpdateCheckResult res;
  res.candidate = remote_release;

  bool newer_oxygen =
      CompareSemver(current_oxygen_version_, remote_release.oxygen_version) < 0;
  bool newer_esr = (!remote_release.firefox_esr_base.empty() &&
                    remote_release.firefox_esr_base != current_esr_base_);

  if (!newer_oxygen && !newer_esr) {
    res.update_available = false;
    res.verified = true;
    res.status_message = "Oxygen Browser is up to date (Firefox ESR 153.8.0).";
    return res;
  }

  res.update_available = true;
  if (!remote_release.signature_verified) {
    res.verified = false;
    res.status_message =
        "Update rejected: cryptographic release signature verification failed.";
    return res;
  }

  auto to_lower = [](std::string_view sv) {
    std::string out(sv);
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
  };
  if (remote_release.sha256_hex.empty() ||
      to_lower(remote_release.sha256_hex) != to_lower(downloaded_sha256_hex)) {
    res.verified = false;
    res.status_message = "Update rejected: SHA-256 package checksum mismatch.";
    return res;
  }

  res.verified = true;
  res.status_message =
      "Verified Oxygen Browser update ready to apply (ESR " +
      remote_release.firefox_esr_base + ").";
  return res;
}

}  // namespace oxygen::update
