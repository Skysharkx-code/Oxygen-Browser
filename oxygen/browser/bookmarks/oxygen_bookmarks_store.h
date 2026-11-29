#ifndef OXYGEN_BROWSER_BOOKMARKS_OXYGEN_BOOKMARKS_STORE_H_
#define OXYGEN_BROWSER_BOOKMARKS_OXYGEN_BOOKMARKS_STORE_H_

#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "oxygen/browser/storage/sqlite_db.h"

namespace oxygen::bookmarks {

inline constexpr int64_t kBookmarksBarFolderId = 1;
inline constexpr int64_t kOtherBookmarksFolderId = 2;

struct BookmarkNode {
  int64_t id = 0;
  int64_t parent_id = kBookmarksBarFolderId;
  bool is_folder = false;
  std::string title;
  std::string url;
  int position = 0;
  int64_t created_at_ms = 0;
};

class OxygenBookmarksStore {
 public:
  OxygenBookmarksStore() = default;
  ~OxygenBookmarksStore() = default;

  bool Initialize(const std::string& db_path);

  int64_t CreateFolder(int64_t parent_id, std::string_view title, int64_t created_at_ms);
  int64_t AddBookmark(int64_t parent_id,
                      std::string_view title,
                      std::string_view url,
                      int64_t created_at_ms);

  bool RenameNode(int64_t id, std::string_view new_title);
  bool MoveNode(int64_t id, int64_t new_parent_id, int new_position);
  bool DeleteNode(int64_t id);

  std::vector<BookmarkNode> GetChildren(int64_t parent_id) const;
  std::vector<BookmarkNode> SearchBookmarks(std::string_view query) const;

  std::string ExportToNetscapeHtml() const;
  size_t ImportFromNetscapeHtml(std::string_view html, int64_t imported_at_ms);

 private:
  void RenderFolderHtml(int64_t folder_id, int indent, std::string& out) const;

  mutable std::mutex mutex_;
  storage::SqliteDatabase db_;
};

}  // namespace oxygen::bookmarks

#endif  // OXYGEN_BROWSER_BOOKMARKS_OXYGEN_BOOKMARKS_STORE_H_
