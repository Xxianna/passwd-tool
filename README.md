# 密码管理器

基于 Dear ImGui 和 SQLCipher 的轻量级桌面密码管理工具。

## 功能

- 使用 SQLCipher (AES-256) 加密本地存储
- 主密码保护 — 首次启动时设置，之后每次启动需要输入
- 分类管理，可折叠树形视图
- 密码条目字段：标题、用户名、密码、备注
- 密码历史记录 — 修改密码时自动保存旧密码
- 实时搜索（标题、用户名、备注）
- 关闭窗口时未保存更改会弹出确认对话框

## 依赖

- [Dear ImGui](https://github.com/ocornut/imgui) — GUI 框架（GLFW + OpenGL3 后端）
- [SQLCipher](https://github.com/sqlcipher/sqlcipher) — 加密 SQLite 数据库
- OpenSSL (libcrypto) — SQLCipher 的加密提供者

## 编译

需要 MSVC 和 CMake。

```bat
cmake -S . -B build -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

可执行文件位于 `build/passwd-tool.exe`。

## 运行

`libcrypto-3-x64.dll`（来自 OpenSSL）需要与可执行文件在同一目录或在 `PATH` 中。

加密数据库文件 `passwd.db` 在首次运行时创建于工作目录。

## 项目结构

```
src/
  main.cpp        — 入口，GLFW/OpenGL 初始化，主循环
  app.h/cpp       — 应用状态和所有 UI 渲染
  database.h/cpp  — SQLCipher 数据库操作（CRUD）
  models.h        — 数据结构（Category, PasswordEntry, PasswordHistoryItem）
```
