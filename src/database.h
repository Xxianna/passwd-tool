#pragma once
#include "models.h"
#include <string>
#include <vector>
#include <functional>

struct sqlite3;

class Database {
public:
    Database();
    ~Database();

    // Returns true if the db file already exists on disk
    static bool dbFileExists(const std::string& path);

    // Open existing encrypted db with password. Returns error message or empty on success.
    std::string open(const std::string& path, const std::string& password);

    // Create new encrypted db with password and schema. Returns error message or empty on success.
    std::string create(const std::string& path, const std::string& password);

    void close();
    bool isOpen() const;

    // Category operations
    std::vector<Category> getCategories();
    int64_t addCategory(const std::string& name);
    bool renameCategory(int64_t id, const std::string& name);
    bool deleteCategory(int64_t id);

    // Entry operations
    std::vector<PasswordEntry> getEntries(int64_t categoryId);
    std::vector<PasswordEntry> getAllEntries();
    PasswordEntry getEntry(int64_t id);
    int64_t addEntry(const PasswordEntry& entry);
    bool updateEntry(const PasswordEntry& entry);
    bool deleteEntry(int64_t id);

    // Password history
    std::vector<PasswordHistoryItem> getPasswordHistory(int64_t entryId);
    void addPasswordHistory(int64_t entryId, const std::string& oldPassword);

    // Search
    std::vector<PasswordEntry> search(const std::string& query);

    std::string lastError() const { return lastError_; }

private:
    sqlite3* db_ = nullptr;
    std::string lastError_;
    std::string dbPath_;

    bool exec(const std::string& sql);
};
