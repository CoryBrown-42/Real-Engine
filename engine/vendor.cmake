include(FetchContent)

# ── GLFW ──────────────────────────────────────────────
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(glfw)

# ── OpenGL ────────────────────────────────────────────
find_package(OpenGL REQUIRED)

# ── Glad ──────────────────────────────────────────────
# Pre-generated Glad2 files (GL 4.1 Core) from engine/vendor/Glad
add_library(Glad OBJECT ${CMAKE_CURRENT_SOURCE_DIR}/vendor/Glad/src/gl.c)
target_include_directories(Glad PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/vendor/Glad/include)

# ── GLM ───────────────────────────────────────────────
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(glm)

# ── Dear ImGui (docking branch) ──────────────────────
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        docking
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(imgui)
add_library(ImGui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(ImGui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(ImGui PUBLIC glfw OpenGL::GL)

# ── Assimp (from MSYS2 MinGW) ────────────────────────
find_package(assimp REQUIRED)

# ── Bullet Physics (from MSYS2 MinGW) ────────────────
# MSYS2 installs bullet with pkg-config support
find_package(Bullet REQUIRED)
add_library(bullet INTERFACE)
target_include_directories(bullet SYSTEM INTERFACE ${BULLET_INCLUDE_DIRS})
target_link_libraries(bullet INTERFACE ${BULLET_LIBRARIES})
