# Frogger Beyond on Linux

A native Linux build of the port: the same recompiled game code and runtime as the Windows version, with an SDL3
window (X11 or Wayland), the Vulkan renderer and SDL3 sound (PipeWire, PulseAudio or ALSA) in place of the Windows
parts.

## Playing

With [RecompLauncher](https://recomplauncher.com): pick your copy of the game when asked and press Play. Without it:

1. Unpack the release's `Linux-x64` archive into a new folder (its files are at the top of the archive): `mkdir FroggerBeyond && tar -xzf FroggerBeyond-*-Linux-x64.tar.gz -C FroggerBeyond`.
2. Put your copy of Frogger Beyond (USA, original Xbox) in the `assets` folder beside the program: the extracted
   files with `default.xbe`, or the disc image (`.iso`). Or name it when starting: `./FroggerBeyond --game=/path/to/game.iso`.
3. Run `./FroggerBeyond`.

It needs a 64-bit x86 system with glibc 2.38 or newer (Ubuntu 24.04, Debian 13, Fedora 40, SteamOS 3.6 and later)
and a graphics card with a Vulkan driver. Saves, settings, logs and screenshots are kept beside the program
(`hdd`, `settings.toml`, `logs`, `Screenshots`); `--data=<folder>` puts them somewhere else.

F10 opens the Recomp Settings menu, as on Windows.

## What differs from Windows

- Vulkan is the only renderer. The Renderer setting is ignored.
- No HDR output, and no FSR or DLSS upscaler.
- The game opens on the main screen; the screen choice is not offered.
- No start-up splash window, Discord status or online co-op window.

## Building

You need clang (17 or newer), CMake 3.25 or newer, Ninja, git, and the development packages SDL builds against.
On Ubuntu or Debian:

```
sudo apt install clang cmake ninja-build git pkg-config libx11-dev libxext-dev libxrandr-dev libxcursor-dev \
  libxi-dev libxfixes-dev libxss-dev libxtst-dev libwayland-dev libxkbcommon-dev wayland-protocols libegl-dev \
  libdrm-dev libgbm-dev libdecor-0-dev libpulse-dev libasound2-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev
```

Put your game's extracted files in the repository's `assets` folder (`default.xbe` must be there), then:

```
linux/build.sh
```

The first build recompiles the game and takes a while. The program is written to `out/linux/FroggerBeyond`, with
its `textures` folder beside it. If `generated/game` already holds the recompiled code (from a Windows build of
the same checkout), that is used and the game is not recompiled again.

## How it is put together

- `main_linux.cpp` - the program's entry, window and event loop. SDL's events are passed on as the Win32 messages
  and key codes the shared code (the menu, keyboard and mouse, the game's own hooks) already reads.
- `platform_linux.cpp` - the screens, crash log, clock and the other small system calls.
- `vk_window.cpp` - the Vulkan surface for the SDL window.
- `audio_sdl.cpp` - sound output.
- `compat/` - a small `windows.h` and friends, so the shared sources compile unchanged.
