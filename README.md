# Password Manager

A lightweight desktop password manager built with Dear ImGui and SQLCipher.

## Features

- Encrypted local storage using SQLCipher (AES-256)
- Master password protection — set on first launch, required on every startup
- Category-based organization with collapsible tree view
- Password entry fields: title, username, password, notes
- Password history tracking — old passwords are saved automatically when changed
- Live search across title, username, and notes
- Unsaved changes confirmation when closing editor

## Dependencies

- [Dear ImGui](https://github.com/ocornut/imgui) — GUI framework (GLFW + OpenGL3 backend)
- [SQLCipher](https://github.com/sqlcipher/sqlcipher) — Encrypted SQLite database
- OpenSSL (libcrypto) — cryptographic provider for SQLCipher

## Building

Requires MSVC and CMake.

```bat
cmake -S . -B build -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The executable will be at `build/passwd-tool.exe`.

## Runtime

`libcrypto-3-x64.dll` (from OpenSSL) must be in the same directory as the executable or on `PATH`.

The encrypted database file `passwd.db` is created in the working directory on first launch.

## Project Structure

```
src/
  main.cpp        — Entry point, GLFW/OpenGL init, main loop
  app.h/cpp       — Application state and all UI rendering
  database.h/cpp  — SQLCipher database operations (CRUD)
  models.h        — Data structures (Category, PasswordEntry, PasswordHistoryItem)
```
