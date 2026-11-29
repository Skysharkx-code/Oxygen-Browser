#include <cassert>
#include <iostream>
#include <string>

#include "oxygen/browser/bookmarks/oxygen_bookmarks_store.h"
#include "oxygen/browser/history/oxygen_history_store.h"

int main() {
  using namespace oxygen::bookmarks;
  using namespace oxygen::history;

  // 1. Bookmarks Store (:memory: SQLite)
  OxygenBookmarksStore bm;
  assert(bm.Initialize(":memory:"));

  int64_t folder_id = bm.CreateFolder(kBookmarksBarFolderId, "Privacy Tools", 1700000000000LL);
  assert(folder_id > 2);

  int64_t b1 = bm.AddBookmark(folder_id, "EFF Cover Your Tracks", "https://coveryourtracks.eff.org/", 1700000001000LL);
  int64_t b2 = bm.AddBookmark(kBookmarksBarFolderId, "Oxygen Docs", "https://oxygenbrowser.org/docs", 1700000002000LL);
  assert(b1 > 0 && b2 > 0);

  auto bar_children = bm.GetChildren(kBookmarksBarFolderId);
  assert(bar_children.size() == 2);

  assert(bm.RenameNode(b2, "Oxygen Browser Documentation"));
  auto search_res = bm.SearchBookmarks("Documentation");
  assert(search_res.size() == 1);
  assert(search_res[0].title == "Oxygen Browser Documentation");

  std::string exported_html = bm.ExportToNetscapeHtml();
  assert(exported_html.find("NETSCAPE-Bookmark-file-1") != std::string::npos);
  assert(exported_html.find("EFF Cover Your Tracks") != std::string::npos);

  OxygenBookmarksStore bm_import;
  assert(bm_import.Initialize(":memory:"));
  size_t imported = bm_import.ImportFromNetscapeHtml(exported_html, 1700000010000LL);
  assert(imported >= 2);

  // 2. History Store (Normal vs Incognito isolation)
  OxygenHistoryStore hist(false);
  assert(hist.Initialize(":memory:"));
  assert(hist.RecordVisit("https://mozilla.org/en-US/", "Mozilla", 1000));
  assert(hist.RecordVisit("https://mozilla.org/en-US/", "Mozilla Home", 2000));
  assert(hist.RecordSearchQuery("gecko architecture", "DuckDuckGo", 2500));

  auto entries = hist.QueryHistory("mozilla", 0, 0, 50);
  assert(entries.size() == 1);
  assert(entries[0].visit_count == 2);
  assert(entries[0].title == "Mozilla Home");

  auto searches = hist.QuerySearchHistory("gecko", 20);
  assert(searches.size() == 1);
  assert(searches[0].engine_name == "DuckDuckGo");

  // Incognito must never persist visits
  OxygenHistoryStore incognito_hist(true);
  assert(incognito_hist.Initialize(":memory:"));
  assert(!incognito_hist.RecordVisit("https://secret.example.com/", "Secret", 3000));
  assert(incognito_hist.QueryHistory("", 0, 0, 50).empty());

  std::cout << "[PASS] test_storage_bookmarks_history\n";
  return 0;
}
