#pragma once
// Linux: the shared sources ask the Win32 platform backend for a new frame; here the window is SDL's
#include <backends/imgui_impl_sdl3.h>
inline void ImGui_ImplWin32_NewFrame() { ImGui_ImplSDL3_NewFrame(); }
