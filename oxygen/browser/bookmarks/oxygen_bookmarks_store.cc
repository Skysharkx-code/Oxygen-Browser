#include "oxygen/browser/bookmarks/oxygen_bookmarks_store.h"

#include <sstream>

namespace oxygen::bookmarks {

namespace {
std::string EscapeHtml(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      default: out.push_back(c); break;
    }
  }
  return out;
}
}  // namespace

bool OxygenBookmarksStore::Initialize(const std::string& db_path) {
  std::lock_guard lock(mutex_);
  if (!db_.Open(db_path)) return false;

  bool ok = db_.Execute(
      "CREATE TABLE IF NOT EXISTS bookmarks ("
      "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
      "  parent_id INTEGER REFERENCES bookmarks(id) ON DELETE CASCADE,"
      "  is_folder INTEGER NOT NULL DEFAULT 0,"
      "  title TEXT NOT NULL,"
      "  url TEXT NOT NULL DEFAULT '',"
      "  position INTEGER NOT NULL DEFAULT 0,"
      "  created_at_ms INTEGER NOT NULL DEFAULT 0"
      ");");
  if (!ok) return false;

  db_.Execute(
      "INSERT OR IGNORE INTO bookmarks (id, parent_id, is_folder, title, position) "
      "VALUES (1, NULL, 1, 'Bookmarks Bar', 0);");
  db_.Execute(
      "INSERT OR IGNORE INTO bookmarks (id, parent_id, is_folder, title, position) "
      "VALUES (2, NULL, 1, 'Other Bookmarks', 1);");
  return true;
}

int64_t OxygenBookmarksStore::CreateFolder(int64_t parent_id,
                                           std::string_view title,
                                           int64_t created_at_ms) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open() || title.empty()) return 0;

  auto pos_stmt = db_.Prepare(
      "SELECT COALESCE(MAX(position) + 1, 0) FROM bookmarks WHERE parent_id = ?1;");
  pos_stmt.BindInt64(1, parent_id);
  int next_pos = (pos_stmt.Step() == SQLITE_ROW) ? pos_stmt.ColumnInt(0) : 0;

  auto stmt = db_.Prepare(
      "INSERT INTO bookmarks (parent_id, is_folder, title, url, position, created_at_ms) "
      "VALUES (?1, 1, ?2, '', ?3, ?4);");
  stmt.BindInt64(1, parent_id);
  stmt.BindText(2, title);
  stmt.BindInt(3, next_pos);
  stmt.BindInt64(4, created_at_ms);
  if (stmt.Step() != SQLITE_DONE) return 0;
  return db_.LastInsertRowId();
}

int64_t OxygenBookmarksStore::AddBookmark(int64_t parent_id,
                                          std::string_view title,
                                          std::string_view url,
                                          int64_t created_at_ms) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open() || url.empty()) return 0;

  auto pos_stmt = db_.Prepare(
      "SELECT COALESCE(MAX(position) + 1, 0) FROM bookmarks WHERE parent_id = ?1;");
  pos_stmt.BindInt64(1, parent_id);
  int next_pos = (pos_stmt.Step() == SQLITE_ROW) ? pos_stmt.ColumnInt(0) : 0;

  auto stmt = db_.Prepare(
      "INSERT INTO bookmarks (parent_id, is_folder, title, url, position, created_at_ms) "
      "VALUES (?1, 0, ?2, ?3, ?4, ?5);");
  stmt.BindInt64(1, parent_id);
  stmt.BindText(2, title.empty() ? url : title);
  stmt.BindText(3, url);
  stmt.BindInt(4, next_pos);
  stmt.BindInt64(5, created_at_ms);
  if (stmt.Step() != SQLITE_DONE) return 0;
  return db_.LastInsertRowId();
}

bool OxygenBookmarksStore::RenameNode(int64_t id, std::string_view new_title) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open() || id <= 2 || new_title.empty()) return false;
  auto stmt = db_.Prepare("UPDATE bookmarks SET title = ?1 WHERE id = ?2;");
  stmt.BindText(1, new_title);
  stmt.BindInt64(2, id);
  return stmt.Step() == SQLITE_DONE && db_.Changes() > 0;
}

bool OxygenBookmarksStore::MoveNode(int64_t id, int64_t new_parent_id, int new_position) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open() || id <= 2 || id == new_parent_id) return false;
  auto stmt =
      db_.Prepare("UPDATE bookmarks SET parent_id = ?1, position = ?2 WHERE id = ?3;");
  stmt.BindInt64(1, new_parent_id);
  stmt.BindInt(2, new_position);
  stmt.BindInt64(3, id);
  return stmt.Step() == SQLITE_DONE && db_.Changes() > 0;
}

bool OxygenBookmarksStore::DeleteNode(int64_t id) {
  std::lock_guard lock(mutex_);
  if (!db_.is_open() || id <= 2) return false;
  auto stmt = db_.Prepare("DELETE FROM bookmarks WHERE id = ?1;");
  stmt.BindInt64(1, id);
  return stmt.Step() == SQLITE_DONE && db_.Changes() > 0;
}

std::vector<BookmarkNode> OxygenBookmarksStore::GetChildren(int64_t parent_id) const {
  std::lock_guard lock(mutex_);
  std::vector<BookmarkNode> list;
  if (!db_.is_open()) return list;

  auto stmt = db_.Prepare(
      "SELECT id, parent_id, is_folder, title, url, position, created_at_ms "
      "FROM bookmarks WHERE parent_id = ?1 ORDER BY position ASC, id ASC;");
  stmt.BindInt64(1, parent_id);
  while (stmt.Step() == SQLITE_ROW) {
    BookmarkNode node;
    node.id = stmt.ColumnInt64(0);
    node.parent_id = stmt.ColumnInt64(1);
    node.is_folder = stmt.ColumnInt(2) != 0;
    node.title = stmt.ColumnText(3);
    node.url = stmt.ColumnText(4);
    node.position = stmt.ColumnInt(5);
    node.created_at_ms = stmt.ColumnInt64(6);
    list.push_back(std::move(node));
  }
  return list;
}

std::vector<BookmarkNode> OxygenBookmarksStore::SearchBookmarks(std::string_view query) const {
  std::lock_guard lock(mutex_);
  std::vector<BookmarkNode> list;
  if (!db_.is_open()) return list;

  std::string pat = "%" + std::string(query) + "%";
  auto stmt = db_.Prepare(
      "SELECT id, parent_id, is_folder, title, url, position, created_at_ms "
      "FROM bookmarks WHERE is_folder = 0 AND (title LIKE ?1 OR url LIKE ?1) "
      "ORDER BY title ASC;");
  stmt.BindText(1, pat);
  while (stmt.Step() == SQLITE_ROW) {
    BookmarkNode node;
    node.id = stmt.ColumnInt64(0);
    node.parent_id = stmt.ColumnInt64(1);
    node.is_folder = false;
    node.title = stmt.ColumnText(3);
    node.url = stmt.ColumnText(4);
    node.position = stmt.ColumnInt(5);
    node.created_at_ms = stmt.ColumnInt64(6);
    list.push_back(std::move(node));
  }
  return list;
}

void OxygenBookmarksStore::RenderFolderHtml(int64_t folder_id,
                                            int indent,
                                            std::string& out) const {
  auto stmt = db_.Prepare(
      "SELECT id, is_folder, title, url, created_at_ms "
      "FROM bookmarks WHERE parent_id = ?1 ORDER BY position ASC;");
  stmt.BindInt64(1, folder_id);
  std::string pad(static_cast<size_t>(indent * 2), ' ');

  while (stmt.Step() == SQLITE_ROW) {
    int64_t id = stmt.ColumnInt64(0);
    bool is_folder = stmt.ColumnInt(1) != 0;
    std::string title = EscapeHtml(stmt.ColumnText(2));
    std::string url = EscapeHtml(stmt.ColumnText(3));
    int64_t add_date = stmt.ColumnInt64(4) / 1000;

    if (is_folder) {
      out += pad + "<DT><H3 ADD_DATE=\"" + std::to_string(add_date) + "\">" + title + "</H3>\n";
      out += pad + "<DL><p>\n";
      RenderFolderHtml(id, indent + 1, out);
      out += pad + "</DL><p>\n";
    } else {
      out += pad + "<DT><A HREF=\"" + url + "\" ADD_DATE=\"" + std::to_string(add_date) +
             "\">" + title + "</A>\n";
    }
  }
}

std::string OxygenBookmarksStore::ExportToNetscapeHtml() const {
  std::lock_guard lock(mutex_);
  std::string out =
      "<!DOCTYPE NETSCAPE-Bookmark-file-1>\n"
      "<META HTTP-EQUIV=\"Content-Type\" CONTENT=\"text/html; charset=UTF-8\">\n"
      "<TITLE>Oxygen Browser Bookmarks</TITLE>\n"
      "<H1>Bookmarks</H1>\n"
      "<DL><p>\n"
      "  <DT><H3 PERSONAL_TOOLBAR_FOLDER=\"true\">Bookmarks Bar</H3>\n"
      "  <DL><p>\n";
  RenderFolderHtml(kBookmarksBarFolderId, 2, out);
  out += "  </DL><p>\n";
  RenderFolderHtml(kOtherBookmarksFolderId, 1, out);
  out += "</DL><p>\n";
  return out;
}

size_t OxygenBookmarksStore::ImportFromNetscapeHtml(std::string_view html,
                                                    int64_t imported_at_ms) {
  size_t imported = 0;
  size_t pos = 0;
  while (pos < html.size()) {
    size_t href_pos = html.find("HREF=\"", pos);
    if (href_pos == std::string_view::npos) break;
    href_pos += 6;
    size_t href_end = html.find('"', href_pos);
    if (href_end == std::string_view::npos) break;
    std::string_view url = html.substr(href_pos, href_end - href_pos);

    size_t tag_close = html.find('>', href_end);
    if (tag_close == std::string_view::npos) break;
    size_t a_close = html.find("</A>", tag_close);
    if (a_close == std::string_view::npos) a_close = html.find("</a>", tag_close);
    if (a_close == std::string_view::npos) break;

    std::string_view title = html.substr(tag_close + 1, a_close - (tag_close + 1));
    if (AddBookmark(kOtherBookmarksFolderId, title, url, imported_at_ms) > 0) {
      ++imported;
    }
    pos = a_close + 4;
  }
  return imported;
}

}  // namespace oxygen::bookmarks
