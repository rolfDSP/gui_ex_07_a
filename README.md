# WxGuiExample

A minimal wxWidgets GUI skeleton (`wxApp` + `wxFrame`) with a CMake build for
Linux and Windows, in Debug and Release variants.

The full documentation is in [doc.pdf](doc.pdf).

## Layout

```
CMakeLists.txt        build definition
CMakePresets.json     ready-made configure/build presets
cmake/                MinGW-w64 toolchain file (Windows cross-compile)
build.sh              convenience build script
src/App.*             application class (entry point)
src/MainFrame.*       main window: menu, status bar, input + log
src/KnobDemoDialog.*  demo dialog for the custom control (menu Demo > Custom Control)
src/controls/         custom controls
  KnobCtrl.*          owner-drawn rotary knob (wxControl subclass)
res/                  Windows resources: icon, manifest, version info
build/                CMake build trees (generated)
exe/<OS>/<Config>/    final executables (generated)
                        exe/Linux/Debug, exe/Linux/Release,
                        exe/Windows/Debug, exe/Windows/Release
```

## Requirements (Linux / WSL)

```sh
sudo apt install build-essential cmake ninja-build libwxgtk3.2-dev   # Linux build
sudo apt install mingw-w64                                           # Windows cross-build
```

The Windows build also needs a prebuilt wxWidgets for MinGW with a CMake config,
by default in `~/opt/wxWidgets-3.2.6-mingw64`. Use a different location with
`export WX_MINGW_ROOT=/path/to/wx` or `-DWX_MINGW_ROOT=...`
(see `cmake/mingw-w64-x86_64.cmake`). A release-only wxWidgets build is fine: the
Debug variant then links against the release libraries.

## Building

Both platforms are built from Linux/WSL; Windows by cross-compiling with MinGW-w64.

```sh
./build.sh                    # everything: Linux + Windows, Debug + Release
./build.sh linux              # Linux Debug + Release
./build.sh windows release    # Windows Release only
```

or with the presets directly (`linux-debug`, `linux-release`, `windows-debug`, `windows-release`):

```sh
cmake --preset windows-release && cmake --build --preset windows-release
```

Results:

```
exe/Linux/Debug/WxGuiExample        exe/Windows/Debug/WxGuiExample.exe
exe/Linux/Release/WxGuiExample      exe/Windows/Release/WxGuiExample.exe
```

The Windows `.exe` is statically linked (wxWidgets and the GCC runtime), so it
needs no extra DLLs. Copy it anywhere or run it straight from WSL.
The Debug `.exe` opens a console window next to the GUI for `std::cout`
output; for Release use `-DAPP_WIN_CONSOLE=ON` to get the same.

## Custom control: KnobCtrl

`src/controls/KnobCtrl` is an example of a custom `wxControl`:

* two-step construction (`KnobCtrl()` + `Create()`), like the built-in controls
* flicker-free, anti-aliased painting (`wxAutoBufferedPaintDC` + `wxGraphicsContext`)
* mouse drag, mouse wheel and keyboard input, focus indicator, disabled state
* custom event `EVT_KNOB_CHANGED` (`event.GetInt()` = new value), sent only on user input
* `DoGetBestClientSize()`, so it works with sizers

```cpp
auto* knob = new KnobCtrl(parent, wxID_ANY, 40, 0, 100);
knob->SetUnit("%");
knob->Bind(EVT_KNOB_CHANGED, [](wxCommandEvent& e) { /* e.GetInt() */ });
```

Try it via **Demo > Custom Control (Knob)...** (Ctrl+K).

## Notes

* Only `Debug` and `Release` configurations exist. A single-config generator
  (Ninja, Makefiles) defaults to `Debug` when `CMAKE_BUILD_TYPE` is not set.
* The output folder is set in `CMakeLists.txt` (`EXE_OUTPUT_DIR`).
* Version, product name and copyright for the `.exe` version info are set at
  the top of `CMakeLists.txt` (`project(... VERSION ...)`, `APP_DISPLAY_NAME` ...).
# gui_ex_07_a
