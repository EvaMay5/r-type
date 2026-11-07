# Building on Windows

The game builds and runs on Windows with the same CMake presets as on Linux. One script
does everything for you; the rest of this page explains what it does and how to fix the
problems we already ran into.

- [Install the tools (once)](#install-the-tools-once)
- [Build with the script](#build-with-the-script)
- [Run the game](#run-the-game)
- [Build by hand](#build-by-hand)
- [How it works](#how-it-works)
- [Troubleshooting](#troubleshooting)

To play with other computers, see [Playing over a network](network-play.md).

---

## Install the tools (once)

1. **Visual Studio 2022** (the free *Community* edition is fine). In *Visual Studio
   Installer*, tick the **Desktop development with C++** workload
   (*Développement Desktop en C++*). In the panel on the right, check that
   **C++ CMake tools for Windows** (*Outils C++ CMake pour Windows*) is ticked: it brings
   CMake **and** Ninja. If you can't find it, open the *Individual components* tab and
   search for `cmake`.
2. **Git for Windows**.

That's all. You don't need to install CMake, Ninja or vcpkg yourself: the script uses the
ones from Visual Studio and installs vcpkg in `C:\vcpkg` the first time.

## Build with the script

From the root of the repository, pick **one**:

- double-click **`scripts\windows-build.bat`**, or
- in a **normal PowerShell** (not a *Developer PowerShell*):

  ```powershell
  .\scripts\windows-build.ps1                  # Release build
  .\scripts\windows-build.ps1 -Config Debug    # Debug build
  .\scripts\windows-build.ps1 -Clean           # delete the build folder first
  ```

The first build takes **10 to 20 minutes**: vcpkg compiles SFML. The next ones take
seconds.

If PowerShell says *"running scripts is disabled on this system"*, use the `.bat` file, or
run `powershell -ExecutionPolicy Bypass -File .\scripts\windows-build.ps1`.

The script:

1. finds Visual Studio and loads the **64-bit (x64)** compiler;
2. finds CMake and Ninja (adds the Visual Studio ones to the `PATH` if needed);
3. finds a full vcpkg clone, or installs one in `C:\vcpkg`, and saves it in your
   `VCPKG_ROOT` user variable;
4. deletes the build folder if it was configured with the 32-bit compiler;
5. runs `cmake --preset windows-release` and `cmake --build --preset windows-release`.

When something is missing, it stops and tells you what to install.

## Run the game

The executables are in `build\windows-release\R-type\` (or `windows-debug`), with a copy of
`assets\` next to them, so you can **double-click** them:

- `r-type_server.exe`: the first time, Windows asks whether to allow it on the network.
  **Allow it**, or no client can connect.
- `r-type_client.exe [host] [port]`: without arguments, it connects to `127.0.0.1 4242`.

The protocol is the same on every OS: a Windows client can play on a Linux server and the
other way round. To join another machine, pass its IP address
(`ip a` on Linux, `ipconfig` on Windows):

```powershell
.\build\windows-release\R-type\r-type_client.exe 192.168.1.42 4242
```

The `.exe` files don't need any DLL: you can zip the `R-type` folder and send it.

## Build by hand

If you want to run the commands yourself:

1. Open a **64-bit** Visual Studio terminal, **one** of:
    - Start menu → **x64 Native Tools Command Prompt for VS 2022** (it is `cmd`; type
      `powershell` in it if you prefer PowerShell);
    - in a normal PowerShell:

      ```powershell
      & "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64
      ```

   Check with `cl`: the first line must say **x64** (*"pour x64"*), not x86.
   The plain *Developer PowerShell for VS 2022* shortcut opens the **32-bit** one.
2. Point `VCPKG_ROOT` to **your** vcpkg clone. The Visual Studio terminal replaces it with
   its own copy, which does not work with our `vcpkg.json`, so set it in every new terminal:

   ```powershell
   $env:VCPKG_ROOT = "C:\vcpkg"
   ```

   No clone yet? `git clone https://github.com/microsoft/vcpkg.git C:\vcpkg` then
   `C:\vcpkg\bootstrap-vcpkg.bat`.
3. Go to the root of the repository (where `CMakePresets.json` is) and build:

   ```powershell
   cmake --list-presets                   # shows windows-debug and windows-release
   cmake --preset windows-release
   cmake --build --preset windows-release
   ```

## How it works

Everything Windows-specific is in `CMakePresets.json` and a few `if(WIN32)` / `if(MSVC)`
blocks; the C++ code is the same on every OS.

| Where | What | Why |
|---|---|---|
| preset `base` | `"generator": "Ninja"` | Without it, CMake uses Visual Studio on Windows, a *multi-config* generator that ignores `CMAKE_BUILD_TYPE`. With Ninja, Linux and Windows behave the same way and the `.exe` files are in the same place. |
| presets `debug`, `release` | condition `hostSystemName != Windows` | Linux presets are hidden on Windows. |
| preset `windows-base` | condition `hostSystemName == Windows` | Windows presets are hidden on Linux. `windows-debug` and `windows-release` inherit it. |
| | `VCPKG_TARGET_TRIPLET=x64-windows-static` | vcpkg builds SFML as **static** libraries: they go inside the `.exe`, no DLL to ship. |
| | `CMAKE_CXX_COMPILER=cl` | The Microsoft compiler (MSVC). |
| | `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>` | The C++ runtime must be static too (`/MT`), like SFML. Mixing `/MT` and `/MD` fails at link time. |
| root `CMakeLists.txt` | `if(MSVC)`: `/permissive-`, `/utf-8` | Makes MSVC follow the C++ standard strictly, so code that builds on Windows also builds with clang on Linux. Sources are UTF-8. |
| `R-engine/CMakeLists.txt` | `if(WIN32)`: `_WIN32_WINNT=0x0A00` | Tells Asio the minimum Windows version (10). |
| `R-type/CMakeLists.txt` | `POST_BUILD` copy of `assets/` | The client looks for `assets/` in the folder it is started from. When you double-click the `.exe`, that is the `.exe` folder. |

## Troubleshooting

Most problems come from the **CMake cache** (`build\<preset>\CMakeCache.txt`): CMake
remembers the compiler, generator and triplet of the first configure. After fixing your
environment, **delete the build folder** (`-Clean` with the script, or
`Remove-Item -Recurse -Force build\windows-release`) and configure again.

| Message | Cause | Fix |
|---|---|---|
| `cl : The term 'cl' is not recognized` | Normal PowerShell, the compiler is not loaded | Use the script, or a 64-bit Visual Studio terminal ([Build by hand](#build-by-hand), step 1). If it still fails, the *Desktop development with C++* workload is missing. |
| `cl` prints *"pour x86"* / *"for x86"* | 32-bit terminal | Open the **x64** terminal ([Build by hand](#build-by-hand), step 1), then delete the build folder. |
| `LNK4272`, `lib\x86` in the error, `LNK1120` with many unresolved externals | Program built in 32-bit, libraries in 64-bit | Same as above: x64 terminal, then delete the build folder. |
| `mismatch detected for 'RuntimeLibrary'` | Mix of static and dynamic C++ runtime | Check `CMAKE_MSVC_RUNTIME_LIBRARY` in `windows-base`, then delete the build folder. |
| `vcpkg ... nécessite un manifeste avec une ligne de base` / `requires a baseline` | `VCPKG_ROOT` points to the vcpkg bundled with Visual Studio (`...\VC\vcpkg`) | Use your own clone: `$env:VCPKG_ROOT = "C:\vcpkg"` ([Build by hand](#build-by-hand), step 2). |
| `Could not find a package configuration file provided by "SFML"` | vcpkg was not used | Check `$env:VCPKG_ROOT`, then delete the build folder. |
| `unable to find a build program corresponding to "Ninja"` | Ninja not in the `PATH` (also shows up after a vcpkg error) | Fix the vcpkg error first. Otherwise tick *C++ CMake tools for Windows*, or `winget install Ninja-build.Ninja`. |
| `Could not read presets from ...` / `No such preset` | Not at the root of the repository, or a Linux preset on Windows | `cd` to the folder that contains `CMakePresets.json`; on Windows use `windows-debug` / `windows-release`. |
| `Generator ... does not match the generator used previously` | Old cache | Delete the build folder. |
| `running scripts is disabled on this system` | PowerShell execution policy | Double-click `scripts\windows-build.bat` instead. |
| Pink/magenta squares instead of sprites | `assets\` not found | Start the client from its own folder (or double-click it); `assets\` is copied there at each build. |
| Clients can't connect / stuck on "connecting..." | Firewall, network or version | See [Playing over a network](network-play.md#troubleshooting). |
