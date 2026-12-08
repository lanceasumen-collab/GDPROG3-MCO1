# Doromon G

A turn-based monster-battling desktop game built in **C++11** with **Dear ImGui**, **OpenGL3**, and **Win32**. Features single-player and local 2-player battle modes, elemental type matchups, multi-skill turn actions, JSON-driven creature data, and custom sprite rendering.

---

## Tech Stack

- **Language:** C++11
- **UI & Rendering:** Dear ImGui (Win32 + OpenGL 3 backend)
- **Data Serialization:** `nlohmann/json`
- **Image / Sprite Loading:** `stb_image`
- **Compiler:** MinGW-w64 (`g++`) or MSVC (`cl.exe`)

---

## Project Structure

```text
GDPROG3-MCO2-GROUP3/
├── build.bat              # Automated MinGW build script
├── src/                   # C++ source and header files
│   ├── main.cpp           # Win32 + OpenGL window entry point
│   ├── GameApp.cpp/.h     # UI screens, texture loading, and battle loop
│   ├── BattleManager.*    # Turn resolution, damage calculation, and faint handling
│   ├── Doromon.*          # Creature stats, types, and skill sets
│   ├── Player.*           # Team roster and active fighter management
│   ├── TurnAction.*       # Action queue and priority execution
│   └── imgui/             # Dear ImGui core and Win32/OpenGL3 backends
└── exe/
    ├── DoromonG.exe       # Compiled Windows executable
    └── assets/            # Doromon sprites and JSON configuration files
```

---

## Quick Start (Prebuilt Executable)

If you just want to play without compiling:

1. Navigate to the `exe/` folder.
2. Double-click **`DoromonG.exe`**.

> **Note:** Keep `DoromonG.exe` inside the same directory as the `assets/` folder so sprites and data files load properly.

---

## Running in Visual Studio Code

### Prerequisites
- [Visual Studio Code](https://code.visualstudio.com/) with the **C/C++** extension (`ms-vscode.cpptools`).
- **MinGW-w64 (`g++`)** installed and added to your Windows `PATH` *(or installed via Dev-C++ at `C:\Program Files (x86)\Dev-Cpp\MinGW64\bin`)*.

### Build & Run Steps
1. Open the project root folder (`GDPROG3-MCO2-GROUP3`) in VS Code (**File > Open Folder...**).
2. Open the integrated terminal (`Ctrl + ~`).
3. Compile the project using the included build script:
   ```powershell
   .\build.bat
   ```
4. Launch the game:
   ```powershell
   .\exe\DoromonG.exe
   ```

---

## Running in Visual Studio (2022 / 2026)

### Prerequisites
- [Visual Studio](https://visualstudio.microsoft.com/) installed with the **Desktop development with C++** workload.

### Option A: Open Folder (No `.sln` File Needed)
1. Launch Visual Studio and click **Open a local folder**, then select `GDPROG3-MCO2-GROUP3`.
2. Open the **Developer PowerShell** inside Visual Studio (**View > Terminal**).
3. Run the build script and launch the executable:
   ```powershell
   .\build.bat
   .\exe\DoromonG.exe
   ```

### Option B: Create an Empty Windows C++ Project (Using MSVC)
If you want native Visual Studio debugging (`F5`) and breakpoints:

1. Create a new **Empty Project** (`C++`, `Windows`, `Console` or `Desktop`) inside the repository root.
2. Right-click **Source Files > Add > Existing Item...** and add all `.cpp` files from `src/` and `src/imgui/`:
   - `src/main.cpp`, `src/GameApp.cpp`, `src/BattleManager.cpp`, `src/Doromon.cpp`, `src/Player.cpp`, `src/TurnAction.cpp`
   - `src/imgui/imgui.cpp`, `src/imgui/imgui_draw.cpp`, `src/imgui/imgui_tables.cpp`, `src/imgui/imgui_widgets.cpp`, `src/imgui/imgui_impl_win32.cpp`, `src/imgui/imgui_impl_opengl3.cpp`
3. Open **Project > Properties** (set Configuration to **All Configurations** and Platform to **x64**):
   - **C/C++ > General > Additional Include Directories:** Add `$(SolutionDir)src;$(SolutionDir)src\imgui` - **Linker > Input > Additional Dependencies:** Add `opengl32.lib;gdi32.lib;dwmapi.lib;user32.lib;\%(AdditionalDependencies)` - **Debugging > Working Directory:** Set to `$(SolutionDir)exe` so the game finds the `assets/` folder when launched with `F5`.
4. Press **`Ctrl + F5`** (or **`F5`** to debug) to build and run.