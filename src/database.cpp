#include "database.h"
#include "sqlite3.h"
#include <filesystem>
#include <cstring>

Database::Database() = default;

Database::~Database() {
    close();
}

bool Database::dbFileExists(const std::string& path) {
    return std::filesystem::exists(path);
}

std::string Database::open(const std::string& path, const std::string& password) {
    close();
    int rc = sqlite3_open(path.c_str(), &db_);
    if (rc != SQLITE_OK) {
        lastError_ = sqlite3_errmsg(db_);
        close();
        return lastError_;
    }
    rc = sqlite3_key(db_, password.c_str(), (int)password.size());
    if (rc != SQLITE_OK) {
        lastError_ = sqlite3_errmsg(db_);
        close();
        return lastError_;
    }
    // Verify the key is correct by running a simple query
    char* errMsg = nullptr;
    rc = sqlite3_exec(db_, "SELECT count(*) FROM sqlite_master;", nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        lastError_ = errMsg ? errMsg : "Invalid password or corrupted database";
        sqlite3_free(errMsg);
        close();
        return lastError_;
    }
    dbPath_ = path;
    return {};
}

std::string Database::create(const std::string& path, const std::string& password) {
    close();
    int rc = sqlite3_open(path.c_str(), &db_);
    if (rc != SQLITE_OK) {
        lastError_ = sqlite3_errmsg(db_);
        close();
        return lastError_;
    }
    rc = sqlite3_key(db_, password.c_str(), (int)password.size());
    if (rc != SQLITE_OK) {
        lastError_ = sqlite3_errmsg(db_);
        close();
        return lastError_;
    }

    const char* schema =
        "PRAGMA foreign_keys = ON;"
        "CREATE TABLE IF NOT EXISTS categories ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  name TEXT NOT NULL UNIQUE"
        ");"
        "CREATE TABLE IF NOT EXISTS entries ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  category_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE CASCADE,"
        "  title TEXT NOT NULL,"
        "  username TEXT DEFAULT '',"
        "  password TEXT DEFAULT '',"
        "  notes TEXT DEFAULT '',"
        "  created_at TEXT DEFAULT (datetime('now','localtime')),"
        "  updated_at TEXT DEFAULT (datetime('now','localtime'))"
        ");"
        "CREATE TABLE IF NOT EXISTS password_history ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  entry_id INTEGER NOT NULL REFERENCES entries(id) ON DELETE CASCADE,"
        "  password TEXT NOT NULL,"
        "  changed_at TEXT DEFAULT (datetime('now','localtime'))"
        ");";

    char* errMsg = nullptr;
    rc = sqlite3_exec(db_, schema, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        lastError_ = errMsg ? errMsg : "Failed to create schema";
        sqlite3_free(errMsg);
        close();
        return lastError_;
    }
    dbPath_ = path;
    return {};
}

void Database::close() {
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
    dbPath_.clear();
}

bool Database::isOpen() const {
    return db_ != nullptr;
}

bool Database::exec(const std::string& sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        lastError_ = errMsg ? errMsg : "SQL error";
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

// ── Categories ──

std::vector<Category> Database::getCategories() {
    std::vector<Category> result;
    const char* sql = "SELECT id, name FROM categories ORDER BY name;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Category c;
            c.id = sqlite3_column_int64(stmt, 0);
            c.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            result.push_back(std::move(c));
        }
    }
    sqlite3_finalize(stmt);
    return result;
}

int64_t Database::addCategory(const std::string& name) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO categories (name) VALUES (?);";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return 0;
    sqlite3_bind_text(stmt, 1, name.c_str(), (int)name.size(), SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return 0;
    }
    sqlite3_finalize(stmt);
    return sqlite3_last_insert_rowid(db_);
}

bool Database::renameCategory(int64_t id, const std::string& name) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE categories SET name = ? WHERE id = ?;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return false;
    sqlite3_bind_text(stmt, 1, name.c_str(), (int)name.size(), SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, id);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::deleteCategory(int64_t id) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "DELETE FROM categories WHERE id = ?;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return false;
    sqlite3_bind_int64(stmt, 1, id);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

// ── Entries ──

static PasswordEntry readEntryFromStmt(sqlite3_stmt* stmt) {
    PasswordEntry e;
    e.id = sqlite3_column_int64(stmt, 0);
    e.category_id = sqlite3_column_int64(stmt, 1);
    const char* txt;
    txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    e.title = txt ? txt : "";
    txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    e.username = txt ? txt : "";
    txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    e.password = txt ? txt : "";
    txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
    e.notes = txt ? txt : "";
    txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
    e.created_at = txt ? txt : "";
    txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
    e.updated_at = txt ? txt : "";
    return e;
}

std::vector<PasswordEntry> Database::getEntries(int64_t categoryId) {
    std::vector<PasswordEntry> result;
    const char* sql = "SELECT id, category_id, title, username, password, notes, created_at, updated_at "
                      "FROM entries WHERE category_id = ? ORDER BY title;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, categoryId);
        while (sqlite3_step(stmt) == SQLITE_ROW)
            result.push_back(readEntryFromStmt(stmt));
    }
    sqlite3_finalize(stmt);
    return result;
}

std::vector<PasswordEntry> Database::getAllEntries() {
    std::vector<PasswordEntry> result;
    const char* sql = "SELECT id, category_id, title, username, password, notes, created_at, updated_at "
                      "FROM entries ORDER BY title;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW)
            result.push_back(readEntryFromStmt(stmt));
    }
    sqlite3_finalize(stmt);
    return result;
}

PasswordEntry Database::getEntry(int64_t id) {
    PasswordEntry e;
    const char* sql = "SELECT id, category_id, title, username, password, notes, created_at, updated_at "
                      "FROM entries WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, id);
        if (sqlite3_step(stmt) == SQLITE_ROW)
            e = readEntryFromStmt(stmt);
    }
    sqlite3_finalize(stmt);
    return e;
}

int64_t Database::addEntry(const PasswordEntry& entry) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO entries (category_id, title, username, password, notes) "
                      "VALUES (?, ?, ?, ?, ?);";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return 0;
    sqlite3_bind_int64(stmt, 1, entry.category_id);
    sqlite3_bind_text(stmt, 2, entry.title.c_str(), (int)entry.title.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, entry.username.c_str(), (int)entry.username.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, entry.password.c_str(), (int)entry.password.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, entry.notes.c_str(), (int)entry.notes.size(), SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return 0;
    }
    sqlite3_finalize(stmt);
    return sqlite3_last_insert_rowid(db_);
}

bool Database::updateEntry(const PasswordEntry& entry) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE entries SET category_id = ?, title = ?, username = ?, password = ?, "
                      "notes = ?, updated_at = datetime('now','localtime') WHERE id = ?;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return false;
    sqlite3_bind_int64(stmt, 1, entry.category_id);
    sqlite3_bind_text(stmt, 2, entry.title.c_str(), (int)entry.title.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, entry.username.c_str(), (int)entry.username.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, entry.password.c_str(), (int)entry.password.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, entry.notes.c_str(), (int)entry.notes.size(), SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 6, entry.id);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::deleteEntry(int64_t id) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "DELETE FROM entries WHERE id = ?;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return false;
    sqlite3_bind_int64(stmt, 1, id);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

// ── Password History ──

std::vector<PasswordHistoryItem> Database::getPasswordHistory(int64_t entryId) {
    std::vector<PasswordHistoryItem> result;
    const char* sql = "SELECT id, entry_id, password, changed_at FROM password_history "
                      "WHERE entry_id = ? ORDER BY changed_at DESC;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, entryId);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            PasswordHistoryItem h;
            h.id = sqlite3_column_int64(stmt, 0);
            h.entry_id = sqlite3_column_int64(stmt, 1);
            const char* txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            h.password = txt ? txt : "";
            txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            h.changed_at = txt ? txt : "";
            result.push_back(std::move(h));
        }
    }
    sqlite3_finalize(stmt);
    return result;
}

void Database::addPasswordHistory(int64_t entryId, const std::string& oldPassword) {
    if (oldPassword.empty())
        return;
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO password_history (entry_id, password) VALUES (?, ?);";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, entryId);
        sqlite3_bind_text(stmt, 2, oldPassword.c_str(), (int)oldPassword.size(), SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

// ── Search ──

std::vector<PasswordEntry> Database::search(const std::string& query) {
    std::vector<PasswordEntry> result;
    if (query.empty())
        return result;
    const char* sql = "SELECT id, category_id, title, username, password, notes, created_at, updated_at "
                      "FROM entries WHERE title LIKE ? OR username LIKE ? OR notes LIKE ? "
                      "ORDER BY title;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        std::string pattern = "%" + query + "%";
        sqlite3_bind_text(stmt, 1, pattern.c_str(), (int)pattern.size(), SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, pattern.c_str(), (int)pattern.size(), SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, pattern.c_str(), (int)pattern.size(), SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW)
            result.push_back(readEntryFromStmt(stmt));
    }
    sqlite3_finalize(stmt);
    return result;
}
