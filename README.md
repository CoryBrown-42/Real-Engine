# RealEngine

A 3D game engine and editor built in C++ with OpenGL.

## Features

- **Component-based architecture** (Transform, Camera, Light, Model, Rigidbody, Particle System)
- **Hierarchical Transform system** with parent-child relationships
- **Full editor UI** with docking, hierarchy panel, inspector, console, scene viewport, stats panel
- **Play/Stop/Pause** controls for previewing gameplay
- **Bullet Physics** integration with rigid body dynamics
- **PBR Material system** with texture slots (albedo, normal, metallic, roughness, AO, emission)
- **Particle System** with multiple emitter shapes and lifetime curves
- **Resource Manager** with reference-counting asset cache
- **Scene serialization** framework
- **Event system** for decoupled communication
- **Input system** with keyboard, mouse, and scroll support
- **Logging system** with severity levels and console panel integration
- **Node-based visual scripting** editor

## Prerequisites

- **MSYS2** with MinGW-w64 toolchain: [Download](https://www.msys2.org/)
- **CMake 3.14+** (install via MSYS2 or [cmake.org](https://cmake.org/download/))
- **Git**

### MSYS2 Packages

After installing MSYS2, open the MinGW64 shell and run:

```bash
pacman -S --noconfirm mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-make mingw-w64-x86_64-assimp mingw-w64-x86_64-bullet
```

### Glad (Pre-generated)

Glad2 OpenGL 4.1 Core loader files are included in `engine/vendor/Glad/`. To regenerate:

```bash
pip install glad2
python -m glad --api gl:core=4.1 --out-path engine/vendor/Glad c
```

All other dependencies (GLFW, GLM, Dear ImGui docking branch) are automatically fetched by CMake via FetchContent.

## Building

From the project root in a shell with MinGW64 in PATH:

```bash
# Ensure MinGW is in PATH
export PATH="/c/msys64/mingw64/bin:$PATH"

# Configure and build
cmake -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=C:/msys64/mingw64 -S . -B build -Wno-dev
cmake --build build
```

Or from PowerShell:

```powershell
$env:PATH = "C:\msys64\mingw64\bin;C:\Program Files\Git\cmd;$env:PATH"
cmake -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=C:/msys64/mingw64 -S . -B build -Wno-dev
cmake --build build
```

## Running

```bash
./build/editor/Editor.exe   # Launch the Editor
./build/game/Game.exe       # Launch the standalone Game
```

## Project Structure

```
RealEngine/
├── CMakeLists.txt          # Root build config
├── engine/                 # Core engine library
│   ├── CMakeLists.txt
│   ├── vendor.cmake        # Third-party dependency config (FetchContent)
│   ├── vendor/Glad/        # Pre-generated OpenGL loader
│   └── src/                # Engine source (Transform, Scene, Renderer, Physics, etc.)
├── editor/                 # Editor executable
│   └── src/main.cpp
├── game/                   # Game executable
│   └── src/main.cpp
├── assets/                 # Runtime assets (models, textures, etc.)
└── scripts/                # Build/utility scripts
```
