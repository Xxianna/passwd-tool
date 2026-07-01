cmake_minimum_required(VERSION 3.16)
project(passwd-tool LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Paths to external dependencies ──
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/thirdparty/imgui" CACHE PATH "Path to imgui")
set(SQLCIPHER_DIR "${CMAKE_SOURCE_DIR}/thirdparty/sqlcipher" CACHE PATH "Path to sqlcipher")
set(GLFW_DIR "${IMGUI_DIR}/examples/libs/glfw" CACHE PATH "Path to GLFW prebuilt")
set(OPENSSL_DIR "${CMAKE_SOURCE_DIR}/thirdparty/openssl" CACHE PATH "Path to OpenSSL")

# ── ImGui sources ──
set(IMGUI_SRCS
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# ── SQLCipher amalgamation ──
set(SQLCIPHER_SRCS
    ${SQLCIPHER_DIR}/sqlite3.c
)

# ── Application sources ──
set(APP_SRCS
    src/main.cpp
    src/app.cpp
    src/database.cpp
    app.rc
)

# ── Executable ──
add_executable(${PROJECT_NAME}
    ${APP_SRCS}
    ${IMGUI_SRCS}
    ${SQLCIPHER_SRCS}
)

# ── Include paths ──
target_include_directories(${PROJECT_NAME} PRIVATE
    src
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${GLFW_DIR}/include
    ${SQLCIPHER_DIR}
    ${OPENSSL_DIR}/include
)

# ── Compile definitions ──
target_compile_definitions(${PROJECT_NAME} PRIVATE
    _CRT_SECURE_NO_WARNINGS
    _CRT_NONSTDC_NO_DEPRECATE
    SQLITE_HAS_CODEC
    SQLITE_TEMP_STORE=2
    SQLITE_EXTRA_INIT=sqlcipher_extra_init
    SQLITE_EXTRA_SHUTDOWN=sqlcipher_extra_shutdown
    SQLITE_THREADSAFE=1
)

# ── Link libraries ──
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(GLFW_LIB_DIR "${GLFW_DIR}/lib-vc2010-64")
else()
    set(GLFW_LIB_DIR "${GLFW_DIR}/lib-vc2010-32")
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
    "${GLFW_LIB_DIR}/glfw3.lib"
    opengl32
    gdi32
    shell32
    "${OPENSSL_DIR}/lib/libcrypto.lib"
    legacy_stdio_definitions
)

# ── MSVC specific ──
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8 /W3)
endif()

# ── Copy assets to output directory ──
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
)

# ── Copy OpenSSL DLL to output directory ──
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${OPENSSL_DIR}/libcrypto-3-x64.dll"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/"
)
