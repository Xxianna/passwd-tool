#include "app.h"
#include "imgui.h"
#include <GLFW/glfw3.h>
#include <cstring>
#include <algorithm>

App::App() = default;

void App::setDbPath(const std::string& path) {
    dbPath_ = path;
    if (Database::dbFileExists(path))
        lockState_ = LockState::NeedUnlock;
    else
        lockState_ = LockState::NeedCreate;
}

void App::reloadCategories() {
    if (db_.isOpen()) {
        categories_ = db_.getCategories();
        needReloadCategories_ = false;
    }
}

void App::render() {
    if (lockState_ != LockState::Unlocked) {
        renderMasterPasswordDialog();
        return;
    }

    if (needReloadCategories_)
        reloadCategories();

    renderMainWindow();

    if (editor_.open)
        renderEditorWindow();
    if (search_.open)
        renderSearchWindow();
    if (newCategory_.open)
        renderNewCategoryDialog();
}

// ── Master Password Dialog ──

void App::renderMasterPasswordDialog() {
    ImGui::OpenPopup("Master Password");
    ImGui::SetNextWindowSize(ImVec2(400, 0));

    if (ImGui::BeginPopupModal("Master Password", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize)) {
        if (lockState_ == LockState::NeedCreate) {
            ImGui::Text("Set a master password for the new database.");
            ImGui::Spacing();
            ImGui::Text("Password:");
            ImGui::InputText("##pw1", masterPw_.pwBuf, sizeof(masterPw_.pwBuf), ImGuiInputTextFlags_Password);
            ImGui::Spacing();
            ImGui::Text("Confirm:");
            ImGui::InputText("##pw2", masterPw_.confirmBuf, sizeof(masterPw_.confirmBuf), ImGuiInputTextFlags_Password);
        } else {
            ImGui::Text("Enter master password to unlock:");
            ImGui::Spacing();
            ImGui::Text("Password:");
            ImGui::InputText("##pw1", masterPw_.pwBuf, sizeof(masterPw_.pwBuf), ImGuiInputTextFlags_Password);
        }

        if (!masterPw_.errorMsg.empty()) {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "%s", masterPw_.errorMsg.c_str());
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        bool enterPressed = ImGui::IsKeyPressed(ImGuiKey_Enter);

        if (lockState_ == LockState::NeedCreate) {
            if ((ImGui::Button("Create", ImVec2(120, 0)) || enterPressed) && masterPw_.pwBuf[0] != '\0') {
                if (strcmp(masterPw_.pwBuf, masterPw_.confirmBuf) != 0) {
                    masterPw_.errorMsg = "Passwords do not match.";
                } else {
                    std::string err = db_.create(dbPath_, masterPw_.pwBuf);
                    if (!err.empty()) {
                        masterPw_.errorMsg = err;
                    } else {
                        lockState_ = LockState::Unlocked;
                        needReloadCategories_ = true;
                        memset(&masterPw_, 0, sizeof(masterPw_));
                        ImGui::CloseCurrentPopup();
                    }
                }
            }
        } else {
            if ((ImGui::Button("Unlock", ImVec2(120, 0)) || enterPressed) && masterPw_.pwBuf[0] != '\0') {
                std::string err = db_.open(dbPath_, masterPw_.pwBuf);
                if (!err.empty()) {
                    masterPw_.errorMsg = "Invalid password.";
                    memset(masterPw_.pwBuf, 0, sizeof(masterPw_.pwBuf));
                } else {
                    lockState_ = LockState::Unlocked;
                    needReloadCategories_ = true;
                    memset(&masterPw_, 0, sizeof(masterPw_));
                    ImGui::CloseCurrentPopup();
                }
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Exit", ImVec2(120, 0))) {
            // Signal to close the app
            glfwSetWindowShouldClose(glfwGetCurrentContext(), GLFW_TRUE);
        }
        ImGui::EndPopup();
    }
}

// ── Main Window ──

void App::renderMainWindow() {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                             ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::Begin("Password Manager", nullptr, flags);

    // Toolbar
    if (ImGui::Button("New Category")) {
        newCategory_.open = true;
        memset(newCategory_.nameBuf, 0, sizeof(newCategory_.nameBuf));
    }
    ImGui::SameLine();
    if (ImGui::Button("New Entry")) {
        if (!categories_.empty()) {
            openEditorNew(categories_[0].id);
        } else {
            newCategory_.open = true;
            memset(newCategory_.nameBuf, 0, sizeof(newCategory_.nameBuf));
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Search")) {
        search_.open = true;
        memset(search_.queryBuf, 0, sizeof(search_.queryBuf));
        search_.results.clear();
    }

    ImGui::Separator();
    ImGui::Spacing();

    // Category tree
    for (auto& cat : categories_) {
        ImGui::PushID((int)cat.id);

        char label[512];
        snprintf(label, sizeof(label), "%s (%d)", cat.name.c_str(), (int)db_.getEntries(cat.id).size());

        if (ImGui::CollapsingHeader(label)) {
            auto entries = db_.getEntries(cat.id);
            for (auto& entry : entries) {
                ImGui::PushID((int)entry.id);
                ImGui::Indent(20);
                if (ImGui::Selectable(entry.title.c_str(), false)) {
                    openEditor(entry.id);
                }
                ImGui::SameLine();
                ImGui::TextDisabled("[%s]", entry.username.c_str());
                ImGui::Unindent(20);
                ImGui::PopID();
            }

            // Quick-add button within category
            ImGui::Indent(20);
            char addLabel[64];
            snprintf(addLabel, sizeof(addLabel), "+ Add entry to %s", cat.name.c_str());
            if (ImGui::SmallButton(addLabel)) {
                openEditorNew(cat.id);
            }
            ImGui::Unindent(20);
        }

        // Context menu for category
        if (ImGui::BeginPopupContextItem()) {
            static char renameBuf[256];
            if (ImGui::MenuItem("Rename")) {
                strncpy(renameBuf, cat.name.c_str(), sizeof(renameBuf) - 1);
                ImGui::OpenPopup("Rename Category");
            }
            if (ImGui::MenuItem("Delete")) {
                db_.deleteCategory(cat.id);
                needReloadCategories_ = true;
            }
            ImGui::EndPopup();

            // Rename popup
            if (ImGui::BeginPopupModal("Rename Category", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::InputText("Name", renameBuf, sizeof(renameBuf));
                if (ImGui::Button("OK", ImVec2(80, 0))) {
                    db_.renameCategory(cat.id, renameBuf);
                    needReloadCategories_ = true;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel", ImVec2(80, 0))) {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
        }

        ImGui::PopID();
    }

    if (categories_.empty()) {
        ImGui::TextDisabled("No categories yet. Click \"New Category\" to get started.");
    }

    ImGui::End();
}

// ── Editor Window ──

void App::renderEditorWindow() {
    if (!editor_.open) return;

    ImGui::SetNextWindowSize(ImVec2(500, 550), ImGuiCond_FirstUseEver);

    const char* title = editor_.isNew ? "New Entry" : "Edit Entry";
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;

    if (!ImGui::Begin(title, &editor_.open, flags)) {
        ImGui::End();
        return;
    }

    // Category combo
    {
        const char* preview = "Select category";
        if (editor_.selectedCategoryIdx >= 0 && editor_.selectedCategoryIdx < (int)categories_.size())
            preview = categories_[editor_.selectedCategoryIdx].name.c_str();

        if (ImGui::BeginCombo("Category", preview)) {
            for (int i = 0; i < (int)categories_.size(); i++) {
                bool selected = (i == editor_.selectedCategoryIdx);
                if (ImGui::Selectable(categories_[i].name.c_str(), selected))
                    editor_.selectedCategoryIdx = i;
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
    }

    ImGui::InputText("Title", editor_.titleBuf, sizeof(editor_.titleBuf));
    ImGui::InputText("Username", editor_.usernameBuf, sizeof(editor_.usernameBuf));

    // Password with show/hide toggle
    ImGuiInputTextFlags pwFlags = editor_.showPassword ? 0 : ImGuiInputTextFlags_Password;
    ImGui::InputText("Password", editor_.passwordBuf, sizeof(editor_.passwordBuf), pwFlags);
    ImGui::SameLine();
    if (ImGui::SmallButton(editor_.showPassword ? "Hide" : "Show"))
        editor_.showPassword = !editor_.showPassword;

    ImGui::InputTextMultiline("Notes", editor_.notesBuf, sizeof(editor_.notesBuf), ImVec2(-1, 80));

    // Check dirty state
    {
        PasswordEntry current;
        current.title = editor_.titleBuf;
        current.username = editor_.usernameBuf;
        current.password = editor_.passwordBuf;
        current.notes = editor_.notesBuf;
        int64_t catId = (editor_.selectedCategoryIdx >= 0 && editor_.selectedCategoryIdx < (int)categories_.size())
                        ? categories_[editor_.selectedCategoryIdx].id : 0;
        current.category_id = catId;

        editor_.dirty = (current.title != editor_.original.title ||
                         current.username != editor_.original.username ||
                         current.password != editor_.original.password ||
                         current.notes != editor_.original.notes ||
                         current.category_id != editor_.original.category_id);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Buttons
    if (ImGui::Button("Save", ImVec2(100, 0))) {
        saveEditor();
        closeEditor();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(100, 0))) {
        if (editor_.dirty) {
            editor_.showCloseConfirm = true;
        } else {
            closeEditor();
        }
    }

    if (editor_.dirty) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1, 1, 0, 1), "[modified]");
    }

    // Password history (only for existing entries)
    if (!editor_.isNew && !editor_.history.empty()) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Password History:");
        for (auto& h : editor_.history) {
            ImGui::TextDisabled("  %s: %s", h.changed_at.c_str(), h.password.c_str());
        }
    }

    // Close confirm popup
    if (editor_.showCloseConfirm) {
        ImGui::OpenPopup("Unsaved Changes");
        if (ImGui::BeginPopupModal("Unsaved Changes", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("You have unsaved changes. Save before closing?");
            ImGui::Spacing();
            if (ImGui::Button("Save", ImVec2(80, 0))) {
                saveEditor();
                closeEditor();
                editor_.showCloseConfirm = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Discard", ImVec2(80, 0))) {
                closeEditor();
                editor_.showCloseConfirm = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(80, 0))) {
                editor_.showCloseConfirm = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }

    // Handle window close (X button)
    if (!editor_.open) {
        if (editor_.dirty) {
            editor_.open = true;  // Re-open to show confirm
            editor_.showCloseConfirm = true;
        } else {
            closeEditor();
        }
    }

    ImGui::End();
}

// ── Search Window ──

void App::renderSearchWindow() {
    ImGui::SetNextWindowSize(ImVec2(450, 400), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Search", &search_.open)) {
        ImGui::End();
        return;
    }

    bool doSearch = false;
    if (ImGui::InputText("Search", search_.queryBuf, sizeof(search_.queryBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
        doSearch = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Go")) doSearch = true;

    // Live search on every keystroke
    static std::string lastQuery;
    std::string currentQuery = search_.queryBuf;
    if (currentQuery != lastQuery) {
        doSearch = true;
        lastQuery = currentQuery;
    }

    if (doSearch && currentQuery.size() >= 1) {
        search_.results = db_.search(currentQuery);
    }

    ImGui::Separator();

    if (currentQuery.empty()) {
        ImGui::TextDisabled("Type to search by title, username, or notes.");
    } else if (search_.results.empty()) {
        ImGui::TextDisabled("No results found.");
    } else {
        for (auto& entry : search_.results) {
            ImGui::PushID((int)entry.id);
            char label[512];
            snprintf(label, sizeof(label), "%s > %s", categoryName(entry.category_id).c_str(), entry.title.c_str());
            if (ImGui::Selectable(label)) {
                openEditor(entry.id);
            }
            ImGui::PopID();
        }
    }

    if (!search_.open) {
        lastQuery.clear();
    }

    ImGui::End();
}

// ── New Category Dialog ──

void App::renderNewCategoryDialog() {
    ImGui::OpenPopup("New Category");
    if (ImGui::BeginPopupModal("New Category", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputText("Name", newCategory_.nameBuf, sizeof(newCategory_.nameBuf));

        bool enterPressed = ImGui::IsKeyPressed(ImGuiKey_Enter);
        if ((ImGui::Button("Create", ImVec2(80, 0)) || enterPressed) && newCategory_.nameBuf[0] != '\0') {
            db_.addCategory(newCategory_.nameBuf);
            needReloadCategories_ = true;
            newCategory_.open = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(80, 0))) {
            newCategory_.open = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

// ── Helpers ──

void App::openEditor(int64_t entryId, bool isNew) {
    editor_.open = true;
    editor_.isNew = isNew;
    editor_.dirty = false;
    editor_.showCloseConfirm = false;
    editor_.entryId = entryId;
    editor_.showPassword = false;

    if (isNew) {
        editor_.original = {};
        memset(editor_.titleBuf, 0, sizeof(editor_.titleBuf));
        memset(editor_.usernameBuf, 0, sizeof(editor_.usernameBuf));
        memset(editor_.passwordBuf, 0, sizeof(editor_.passwordBuf));
        memset(editor_.notesBuf, 0, sizeof(editor_.notesBuf));
        editor_.history.clear();
    } else {
        editor_.original = db_.getEntry(entryId);
        editor_.history = db_.getPasswordHistory(entryId);
        loadEditorBuffers();
    }
}

void App::openEditorNew(int64_t categoryId) {
    openEditor(0, true);
    editor_.selectedCategoryIdx = categoryIndex(categoryId);
}

void App::loadEditorBuffers() {
    auto& e = editor_.original;
    strncpy(editor_.titleBuf, e.title.c_str(), sizeof(editor_.titleBuf) - 1);
    strncpy(editor_.usernameBuf, e.username.c_str(), sizeof(editor_.usernameBuf) - 1);
    strncpy(editor_.passwordBuf, e.password.c_str(), sizeof(editor_.passwordBuf) - 1);
    strncpy(editor_.notesBuf, e.notes.c_str(), sizeof(editor_.notesBuf) - 1);
    editor_.selectedCategoryIdx = categoryIndex(e.category_id);
}

void App::syncEditorFromBuffers() {
    PasswordEntry e;
    e.id = editor_.entryId;
    e.title = editor_.titleBuf;
    e.username = editor_.usernameBuf;
    e.password = editor_.passwordBuf;
    e.notes = editor_.notesBuf;
    if (editor_.selectedCategoryIdx >= 0 && editor_.selectedCategoryIdx < (int)categories_.size())
        e.category_id = categories_[editor_.selectedCategoryIdx].id;
    editor_.editing = e;
}

void App::saveEditor() {
    syncEditorFromBuffers();
    auto& e = editor_.editing;

    if (editor_.isNew) {
        db_.addEntry(e);
    } else {
        // If password changed, save old one to history
        if (e.password != editor_.original.password) {
            db_.addPasswordHistory(editor_.entryId, editor_.original.password);
        }
        db_.updateEntry(e);
    }
    needReloadCategories_ = true;
}

void App::closeEditor() {
    editor_.open = false;
    editor_.dirty = false;
    editor_.showCloseConfirm = false;
    editor_.isNew = false;
    editor_.entryId = 0;
    editor_.history.clear();
    memset(editor_.titleBuf, 0, sizeof(editor_.titleBuf));
    memset(editor_.usernameBuf, 0, sizeof(editor_.usernameBuf));
    memset(editor_.passwordBuf, 0, sizeof(editor_.passwordBuf));
    memset(editor_.notesBuf, 0, sizeof(editor_.notesBuf));
}

std::string App::categoryName(int64_t id) const {
    for (auto& c : categories_)
        if (c.id == id) return c.name;
    return "?";
}

int App::categoryIndex(int64_t id) const {
    for (int i = 0; i < (int)categories_.size(); i++)
        if (categories_[i].id == id) return i;
    return 0;
}
