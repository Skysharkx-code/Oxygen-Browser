#include <cassert>
#include <iostream>

#include "oxygen/browser/downloads/oxygen_download_manager.h"
#include "oxygen/browser/net/oxygen_necko_channel_observer.h"

int main() {
  using namespace oxygen::downloads;
  using namespace oxygen::net;
  using namespace oxygen::privacy;
  using namespace oxygen::security;

  OxygenSecurityManager sec;
  OxygenDownloadManager dl(sec);
  assert(dl.Initialize(":memory:"));

  int64_t id = dl.StartDownload("https://releases.oxygenbrowser.org/oxygen-1.0.0.tar.xz",
                                "oxygen-1.0.0.tar.xz",
                                "/home/user/Downloads",
                                "application/x-xz",
                                1000000,
                                true,
                                1700000000000LL);
  assert(id > 0);
  assert(dl.UpdateProgress(id, 400000, 200000));
  assert(dl.PauseDownload(id));
  auto item_paused = dl.GetDownload(id);
  assert(item_paused.has_value());
  assert(item_paused->state == DownloadState::kPaused);

  assert(dl.ResumeDownload(id));
  assert(dl.UpdateProgress(id, 1000000, 250000));
  auto item_done = dl.GetDownload(id);
  assert(item_done.has_value());
  assert(item_done->state == DownloadState::kCompleted);

  // Necko Channel Observer end-to-end decision pipeline
  AdBlockEngine adblock;
  adblock.LoadFilterList("||ads.badnetwork.org^\n");
  TrackerProtectionEngine tracker;
  OxygenNeckoChannelObserver observer(adblock, tracker, sec);

  auto blocked = observer.OnModifyRequest("https://ads.badnetwork.org/track.js", "news.org", true, false);
  assert(blocked.cancel_channel == true);
  assert(blocked.nsresult_abort_code == 0x80004004u);

  auto upgraded = observer.OnModifyRequest("http://example.org/article?utm_campaign=spring", "example.org", false, true);
  assert(upgraded.cancel_channel == false);
  assert(upgraded.redirect_to_url == "https://example.org/article");

  bool has_gpc = false;
  for (const auto& [k, v] : upgraded.request_headers) {
    if (k == "Sec-GPC" && v == "1") has_gpc = true;
  }
  assert(has_gpc);

  std::cout << "[PASS] test_downloads_and_observer\n";
  return 0;
}
