#ifndef OXYGEN_COMMON_OXYGEN_CONSTANTS_H_
#define OXYGEN_COMMON_OXYGEN_CONSTANTS_H_

#include <cstdint>
#include <string_view>

namespace oxygen {

inline constexpr std::string_view kBrowserName = "Oxygen Browser";
inline constexpr std::string_view kBrowserVersion = "1.0.0";
inline constexpr std::string_view kFirefoxEsrBaseVersion = "153.8.0esr";
inline constexpr std::string_view kGeckoVersion = "153.0";
inline constexpr std::string_view kUpstreamReleaseTag = "FIREFOX_153_8_0esr_RELEASE";
inline constexpr std::string_view kUserAgentProduct = "Oxygen/1.0.0";

inline constexpr std::string_view kOxygenNewTabUrl = "about:newtab";
inline constexpr std::string_view kOxygenSettingsUrl = "about:oxygen-settings";
inline constexpr std::string_view kOxygenAboutUrl = "about:oxygen-about";
inline constexpr std::string_view kOxygenPrivacyUrl = "about:oxygen-privacy";
inline constexpr std::string_view kOxygenExtensionsUrl = "about:oxygen-extensions";

inline constexpr std::string_view kSearchGoogle = "https://www.google.com/search?q={searchTerms}";
inline constexpr std::string_view kSearchBing = "https://www.bing.com/search?q={searchTerms}";
inline constexpr std::string_view kSearchDuckDuckGo = "https://duckduckgo.com/?q={searchTerms}";
inline constexpr std::string_view kSearchPerplexity = "https://www.perplexity.ai/search?q={searchTerms}";

inline constexpr uint32_t kColorEmeraldGreen = 0xFF10B981;
inline constexpr uint32_t kColorCyan = 0xFF06B6D4;
inline constexpr uint32_t kColorDeepBlue = 0xFF0F172A;
inline constexpr uint32_t kColorGraphite = 0xFF18181B;
inline constexpr uint32_t kColorAmoledBlack = 0xFF000000;

}  // namespace oxygen

#endif  // OXYGEN_COMMON_OXYGEN_CONSTANTS_H_
