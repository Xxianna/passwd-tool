#pragma once
#include <string>
#include <vector>
#include <cstdint>

struct Category {
    int64_t id = 0;
    std::string name;
};

struct PasswordEntry {
    int64_t id = 0;
    int64_t category_id = 0;
    std::string title;
    std::string username;
    std::string password;
    std::string notes;
    std::string created_at;
    std::string updated_at;
};

struct PasswordHistoryItem {
    int64_t id = 0;
    int64_t entry_id = 0;
    std::string password;
    std::string changed_at;
};
