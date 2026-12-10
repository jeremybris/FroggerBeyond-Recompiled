# Frogger Beyond - XBE Recomp

An unofficial native PC port of the original Xbox version of Frogger Beyond, made by static recompilation, with extended graphics options and other enhancements.

This port was created using the [Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp) tool. A copy of its SDK, with this port's changes, is in `sdk`.

> [!NOTE]
> This project does not include any game assets or game code. You must provide the files from your own legally acquired copy of the game to build and play.

## Installation

- Build the project (see Building below).
- Put your game files in the `assets` folder beside the exe. This can be an ISO, or the extracted data files.
- Run `FroggerBeyond.exe`.
- Recomp settings are in the game's own Options menu, under Recomp Settings, or in `settings.toml` beside the exe.

## Features

### Display
- Any resolution, windowed or full screen, with widescreen support.
- **HDR** output on HDR screens, with paper white and peak brightness sliders.

### Graphics
- **Frame rate cap** from 30 to 240 or unlimited. Water ripple particles are stepped by elapsed time, so they look the same above 60.
- Upscalers, anti-aliasing, texture filtering and sharpening from the SDK.

### Controller
Supports Xbox, PlayStation and Switch controllers, with hot plugging and rumble.

### General
- **Recomp Settings** page in the game's Options menu, styled after the game's own menus.
- **Skip opening cutscene** option.

### Miscellaneous
- **Boot Splash** - Place a `splash.png` (or `.bmp`) beside the exe to display a splash screen at launch.

## Known limits

- Tested mostly in the menus and the tutorial level; later levels have had little testing.
- Above 60 frames a second an effect other than the water ripples may still run differently.
- HDR was checked by measurement, not on an HDR screen by eye.

## System Requirements

### Minimum
- **OS**
  - Windows 10 64-bit
- **GPU** with support for Direct3D 12

## Building

### 1. Clone the Repository
Clone this repository using [Git](https://git-scm.com/).

### 2. Add the Required Game Files
Place your extracted game data files in the `assets` folder. `default.xbe` must be there, with the game's folders beside it.

### 3. Install Dependencies
Install Visual Studio 2022 with **Desktop development with C++**, **C++ Clang tools for Windows** and **C++ CMake tools for Windows** (`build.bat` offers to add the last two).

### 4. Build the Project
Run `build.bat`. The first build recompiles the game and takes a while. The exe is written to `out\build\release`.

## Repository layout

- `src` - this port's own code: game fixes and hooks, the Options menu entry, widescreen.
- `config` - the recompiler's input: function addresses, hand-found symbols and hooks. `make_config.sh` rebuilds `game.toml` from analysis files made from the game, which are not in this repository.
- `sdk` - the Xbox XBE Recomp SDK (MIT), with this port's changes.
- `textures` - the port's own menu label art and the script that makes it.
- `tools` - small scripts used while reverse engineering.

## Credits

- [Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp), the recompiler and runtime this is built on.
- [XenonRecomp](https://github.com/hedge-dev/XenonRecomp) for the overridable function layout and instruction hooks.
- [Zydis](https://github.com/zyantific/zydis) for decoding x86 instructions, [toml++](https://github.com/marzer/tomlplusplus) for the configs, [Dear ImGui](https://github.com/ocornut/imgui) for the settings overlay and [SDL](https://github.com/libsdl-org/SDL) for the window, input and controllers.
