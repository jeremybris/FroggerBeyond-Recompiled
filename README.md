# Frogger Beyond - XBE Recomp

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

An unofficial native PC port of the original Xbox version of Frogger Beyond, made by static recompilation, with extended graphics options and other enhancements.

This port was created using the [Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp) tool. A copy of its SDK, with this port's changes, is in `sdk`.

> [!NOTE]
> This project does not include any game assets: no disc image, no extracted files, and none of the game's data. You must provide the files from your own legally acquired copy of the game to play. The source here has none of the game's code either; the release's program is the port built from that copy's code, and does nothing without the copy.

## How to play

You need your own copy of the original Xbox game (USA release): its disc image (`.iso`), or the files extracted from it with `default.xbe` at the top.

- **With RecompLauncher:** pick your copy when asked and press Play. The port's settings show on the game's page.
- **Without it:** put your copy in the `assets` folder beside the exe and start `FroggerBeyond.exe`.
- **On Linux:** RecompLauncher works the same way. Without it, unpack the archive into a new folder, put your copy in the `assets` folder beside the program and run `./FroggerBeyond`. See [linux/README.md](linux/README.md).

Recomp settings are also in the game's own Options menu, under Recomp Settings, and in `settings.toml`.

Get the zip from [Releases](https://github.com/jeremybris/FroggerBeyond-Recompiled/releases), or build the project yourself (see Building below).

### Launcher options

All off unless given; without them the game behaves as before.

| Option | What it does |
|---|---|
| `--game=<path>` | The copy to play: a disc image (`.iso`) or the folder with `default.xbe`, instead of `assets`. |
| `--data=<path>` | One folder for everything the game writes: settings, saves (`hdd`), logs, crash dumps, the shader cache (`cache`), screenshots. The `RECOMPLAUNCHER_DATA` environment variable does the same. Without either it is the exe's folder. |
| `--no-dialogs` | Ends with an exit code instead of showing a message box when the copy is missing or is another release. |

## Features

### Display
- Any resolution, windowed or full screen, with widescreen support: more of the level at the sides, with the lives and coin counters in the corners at their normal shape.
- **HDR** output on HDR screens, with paper white and peak brightness sliders.

### Graphics
- **Frame rate cap** from 30 to 240 or unlimited. Water ripple particles are stepped by elapsed time, so they look the same above 60.
- Upscalers, anti-aliasing, texture filtering and sharpening from the SDK.

### Controller
Supports Xbox, PlayStation and Switch controllers, with hot plugging and rumble.

### General
- **Recomp Settings** page in the game's Options menu, styled after the game's own menus. Its **Default** button puts every setting in that menu back to how it was on a first install, after asking.
- **Exit** on the main menu quits the game after its own "Are you sure?" question. In a level, Pause > Quit has a third answer, **Quit to Desktop**, beside the game's own Yes (back to the main menu) and No.
- **Skip opening cutscene** option.
- **Language** in the Recomp Settings menu, standing in for the Xbox dashboard's language setting: English, Chinese, Hindi, Spanish, French, Arabic, Bengali, Portuguese, Russian and Urdu. The first start picks your computer's language; after that only you change it. This USA release never asks the console for its language and has English text only, so for now every choice plays in English: the others are placeholders for a language pack.

### Miscellaneous
- **Boot Splash** - Place a `splash.png` (or `.bmp`) beside the exe to display a splash screen at launch.

## Known limits

- The Linux build has been run on software Vulkan under WSL only: not yet on a real graphics card, a Steam Deck or with a controller. It has no HDR, upscalers or Direct3D renderer (see [linux/README.md](linux/README.md)).
- Tested mostly in the menus and the tutorial level; later levels have had little testing.
- Above 60 frames a second an effect other than the water ripples may still run differently.
- HDR was checked by measurement, not on an HDR screen by eye.

## System Requirements

### Minimum
- **OS**
  - Windows 10 64-bit
  - or 64-bit x86 Linux with glibc 2.38 or newer (Ubuntu 24.04, Debian 13, Fedora 40, SteamOS 3.6)
- **GPU** with support for Direct3D 12 (Windows) or Vulkan (Linux)

## Building

### 1. Clone the Repository
Clone this repository using [Git](https://git-scm.com/).

### 2. Add the Required Game Files
Place your extracted game data files in the `assets` folder. `default.xbe` must be there, with the game's folders beside it.

### 3. Install Dependencies
Install Visual Studio 2022 with **Desktop development with C++**, **C++ Clang tools for Windows** and **C++ CMake tools for Windows** (`build.bat` offers to add the last two).

### 4. Build the Project
Run `build.bat`. The first build recompiles the game and takes a while. The exe is written to `out\build\release`.

### Linux
See [linux/README.md](linux/README.md): `linux/build.sh` builds it with clang, CMake and Ninja.

## Repository layout

- `src` - this port's own code: game fixes and hooks, the Options menu entry, widescreen.
- `config` - the recompiler's input: function addresses, hand-found symbols and hooks. `make_config.sh` rebuilds `game.toml` from analysis files made from the game, which are not in this repository.
- `sdk` - the Xbox XBE Recomp SDK (MIT), with this port's changes.
- `linux` - the Linux build: the SDL window, sound and system code that stand in for the Windows parts.
- `textures` - the port's own menu label art and the script that makes it.
- `tools` - small scripts used while reverse engineering.
- `recomplauncher.json` - what RecompLauncher needs to set the game up; `release.bat <version>` puts it in the release zip.

## Credits

- [Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp), the recompiler and runtime this is built on.
- [XenonRecomp](https://github.com/hedge-dev/XenonRecomp) for the overridable function layout and instruction hooks.
- [Zydis](https://github.com/zyantific/zydis) for decoding x86 instructions, [toml++](https://github.com/marzer/tomlplusplus) for the configs, [Dear ImGui](https://github.com/ocornut/imgui) for the settings overlay and [SDL](https://github.com/libsdl-org/SDL) for the window, input and controllers.
