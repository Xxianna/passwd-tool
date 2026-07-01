#include "app.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include "embedded_font.h"
#include "embedded_icon.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <vector>

#define GL_SILENCE_DEPRECATION

#ifdef _WIN32
#pragma comment(linker, "/subsystem:windows /entry:mainCRTStartup")
#include <windows.h>
#endif

static void glfw_error_callback(int error, const char* description) {
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

static std::string getExeDir() {
    return std::filesystem::current_path().string();
}

static std::string getDbPath() {
    auto exePath = std::filesystem::absolute("./passwd.db");
    return exePath.string();
}

int main(int, char**) {
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit())
        return 1;

    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(1280, 800, "密码管理器", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // Set window icon from embedded ICO data
#ifdef _WIN32
    {
        // Parse ICO file: skip 6-byte header, find best image entry
        struct ICOEntry { uint8_t w, h, colors, reserved; uint16_t planes, bpp; uint32_t size, offset; };
        const uint8_t* ico = embedded_icon_ico;
        uint16_t count = *(uint16_t*)(ico + 4);
        const ICOEntry* entries = (const ICOEntry*)(ico + 6);
        // Find largest entry
        int best = 0;
        for (int i = 1; i < count; i++) {
            if (entries[i].size > entries[best].size) best = i;
        }
        HICON hIcon = (HICON)CreateIconFromResourceEx(
            (PBYTE)(ico + entries[best].offset), entries[best].size,
            TRUE, 0x00030000, 0, 0, LR_DEFAULTCOLOR);
        if (hIcon) {
            HWND hwnd = glfwGetWin32Window(window);
            SendMessageA(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
            SendMessageA(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
        }
    }
#endif

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

    // Load Chinese font from embedded data
    {
        void* fontData = malloc(embedded_font_ttf_size);
        memcpy(fontData, embedded_font_ttf, embedded_font_ttf_size);
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas = true;
        io.Fonts->AddFontFromMemoryTTF(fontData, embedded_font_ttf_size, 18.0f, &cfg,
            io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
    }

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    ImVec4 clear_color = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);

    App app;
    app.setDbPath(getDbPath());

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        if (glfwGetWindowAttrib(window, GLFW_ICONIFIED))
            continue;

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        app.render();

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(clear_color.x * clear_color.w, clear_color.y * clear_color.w,
                     clear_color.z * clear_color.w, clear_color.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
