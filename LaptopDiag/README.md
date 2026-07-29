# LaptopDiag

Cross-environment laptop diagnostic and grading software for Windows 10/11 and WinPE.

## Requirements

- Windows 10/11 x64
- Visual Studio 2022 with C++ desktop development
- CMake 3.25+
- [vcpkg](https://vcpkg.io/) with manifest mode

## Dependencies (via vcpkg)

- cpr
- nlohmann-json
- sqlite3

Fetched at configure time via CMake FetchContent:

- Dear ImGui (docking branch)
- ImPlot

## Build (Normal Windows)

```powershell
cd LaptopDiag
vcpkg install
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=[path-to-vcpkg]/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build . --config Release
```

Output: `build/bin/Release/LaptopDiag.exe`

## Build (WinPE)

```powershell
cmake .. -DCMAKE_BUILD_TYPE=Release -DWINPE_BUILD=ON -DCMAKE_TOOLCHAIN_FILE=[path-to-vcpkg]/scripts/buildsystems/vcpkg.cmake
cmake --build . --config Release
```

## WinPE ISO

```powershell
.\scripts\build-winpe-iso.ps1 -LaptopDiagExe ".\build\bin\Release\LaptopDiag.exe"
```

## Fonts

Place font files in `assets/fonts/`:

- `Roboto-Regular.ttf`
- `Roboto-Bold.ttf`
- `assets/icons/fontawesome-webfont.ttf` (optional)

The app falls back to the default ImGui font if these are missing.

## Features

- WinPE vs Normal Windows runtime detection
- Hardware detection: CPU, RAM, Storage, Display, GPU, Battery, Network, Ports, Audio, Input, Webcam, Thermal
- Weighted grading algorithm with WinPE asterisk suffix
- Cloud API integration (auth, subscription, scan sync)
- Offline-first SQLite cache with DPAPI-encrypted JWT storage
- HTML report generation with QR codes
- Dear ImGui + DirectX 11 UI

## Data Directory

- Normal Windows: `%LOCALAPPDATA%\LaptopDiag\`
- WinPE: `X:\LaptopDiag\`
