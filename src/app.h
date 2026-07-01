#pragma once
#include "database.h"
#include <string>
#include <vector>
#include <set>

enum class LockState {
    NeedCreate,   // DB doesn't exist, need to set master password
    NeedUnlock,   // DB exists, need to enter master password
    Unlocked      // DB is open and ready
};

struct EditorState {
    bool open = false;
    bool isNew = false;
    bool dirty = false;
    bool showCloseConfirm = false;
    int64_t entryId = 0;
    PasswordEntry editing;
    PasswordEntry original;
    std::vector<PasswordHistoryItem> history;
    char titleBuf[512] = {};
    char usernameBuf[256] = {};
    char passwordBuf[256] = {};
    char notesBuf[4096] = {};
    int selectedCategoryIdx = 0;
    bool showPassword = false;
};

struct SearchState {
    bool open = false;
    char queryBuf[256] = {};
    std::vector<PasswordEntry> results;
};

struct MasterPwState {
    char pwBuf[256] = {};
    char confirmBuf[256] = {};
    std::string errorMsg;
};

struct NewCategoryState {
    bool open = false;
    char nameBuf[256] = {};
};

class App {
public:
    App();

    // Call once per frame
    void render();

    // Database path
    void setDbPath(const std::string& path);
    const std::string& dbPath() const { return dbPath_; }

    bool isUnlocked() const { return lockState_ == LockState::Unlocked; }

private:
    Database db_;
    std::string dbPath_;
    LockState lockState_ = LockState::NeedCreate;

    // Cached data
    std::vector<Category> categories_;
    bool needReloadCategories_ = true;
    std::set<int64_t> expandedCategories_;

    // UI states
    MasterPwState masterPw_;
    EditorState editor_;
    SearchState search_;
    NewCategoryState newCategory_;
    int newEntryCategoryId_ = 0;
    bool showNewEntry_ = false;
    int64_t renameCategoryId_ = 0;
    char renameCategoryBuf_[256] = {};
    bool showRenameCategory_ = false;

    // Rendering methods
    void renderMasterPasswordDialog();
    void renderMainWindow();
    void renderEditorWindow();
    void renderSearchWindow();
    void renderNewCategoryDialog();

    // Helpers
    void reloadCategories();
    void openEditor(int64_t entryId, bool isNew = false);
    void openEditorNew(int64_t categoryId);
    void saveEditor();
    void closeEditor();
    void loadEditorBuffers();
    void syncEditorFromBuffers();
    std::string categoryName(int64_t id) const;
    int categoryIndex(int64_t id) const;
};
