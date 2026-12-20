# Nexus ImGui Blue Loader

A professional, modern **Dear ImGui** (Win32 + DirectX 11) loader UI featuring:
- **Blue Theme**: Deep navy/obsidian surfaces with electric blue accents and subtle glowing borders.
- **Animated Background**: Real-time floating constellation particles with connecting lines and a pulsing radial blue glow.
- **Custom Borderless Window**: Draggable custom title bar with minimize & close buttons and Windows 11 rounded corners.
- **Authentication Screen**: Clean login card with progress bar animation.
- **6 Placeholder Panels**: `Panel One` through `Panel Six` with toggle switches, sliders, mode/preset dropdowns, and a `LOAD PANEL` action bar.

## Renaming Panels
Open `src/ui/LoaderUI.cpp` and edit `kPanelNames` and `kPanelSubtitles` to customize the 6 panel names.

## Building (Windows)
Requires **CMake 3.20+**, **Git**, and **Visual Studio 2022** (with C++ Desktop Development workload).

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

The compiled executable will be at:
`build\Release\ImGuiBlueLoader.exe`
