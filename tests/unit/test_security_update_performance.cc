#include <cassert>
#include <iostream>
#include <vector>

#include "oxygen/browser/performance/memory_saver.h"
#include "oxygen/browser/security/oxygen_security.h"
#include "oxygen/browser/update/oxygen_update_manager.h"

int main() {
  using namespace oxygen::security;
  using namespace oxygen::update;
  using namespace oxygen::performance;

  // 1. Security Manager (HTTPS-First & Download risk)
  OxygenSecurityManager sec;
  assert(sec.https_first_enabled());
  assert(sec.UpgradeUrlToHttpsIfNeeded("http://example.com/path") == "https://example.com/path");
  // Localhost must stay HTTP
  assert(sec.UpgradeUrlToHttpsIfNeeded("http://localhost:8080/dev") == "http://localhost:8080/dev");

  assert(sec.EvaluateDownloadRisk("report.pdf", "https://docs.example.com/report.pdf") ==
         DownloadRiskLevel::kSafe);
  assert(sec.EvaluateDownloadRisk("installer.exe", "https://releases.example.com/installer.exe") ==
         DownloadRiskLevel::kWarnExecutableOrArchive);

  // 2. Update Manager (Semver & SHA-256 verification)
  OxygenUpdateManager upd;
  assert(upd.GetUpdateManifestEndpoint().find("stable") != std::string::npos);

  ReleaseMetadata rel;
  rel.oxygen_version = "1.1.0";
  rel.firefox_esr_base = "153.9.0esr";
  rel.sha256_hex = "abcdef1234567890";
  rel.signature_verified = true;

  auto ok_check = upd.EvaluateRelease(rel, "ABCDEF1234567890");
  assert(ok_check.update_available == true);
  assert(ok_check.verified == true);

  auto bad_hash = upd.EvaluateRelease(rel, "0000000000000000");
  assert(bad_hash.verified == false);

  // 3. Memory Saver Manager
  MemorySaverManager mem(PerformanceProfile::kLowMemoryMode);
  std::vector<TabRuntimeInfo> tabs = {
      {1, "https://active.example.com", true, false, false, false, 0, 120000, TabPowerState::kActive},
      {2, "https://music.example.com", false, false, true, false, 5000, 95000, TabPowerState::kActive},
      {3, "https://pinned.example.com", false, true, false, false, 5000, 60000, TabPowerState::kActive},
      {4, "https://idle.example.com", false, false, false, false, 5000, 180000, TabPowerState::kActive},
  };
  mem.EvaluateTabs(tabs);
  assert(tabs[0].state == TabPowerState::kActive);
  assert(tabs[1].state != TabPowerState::kDiscarded);  // audio playing protected
  assert(tabs[2].state != TabPowerState::kDiscarded);  // pinned protected
  assert(tabs[3].state == TabPowerState::kDiscarded);  // idle background tab discarded

  std::cout << "[PASS] test_security_update_performance\n";
  return 0;
}
