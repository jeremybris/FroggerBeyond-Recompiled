#pragma once
// Linux: what linux/*.cpp and linux/compat/windows.h share
#include <cstdint>
#include <string>

namespace plat {

std::string Utf8(const std::wstring& w);
std::string Utf8(const wchar_t* w);
std::wstring Wide(const std::string& s);

// the keyboard and mouse buttons as Windows virtual keys: set from the window's events, read by GetAsyncKeyState
uint32_t VirtualKey(int sdl_scancode);
void SetKey(uint32_t vk, bool down);
void ClearKeys();
bool KeyDown(uint32_t vk);
// mouse movement since the last read (the keyboard code's mouse aiming and camera)
void AddMouseMotion(float dx, float dy);
void TakeMouseMotion(int& dx, int& dy);

bool MouseOverWindow();     // the pointer is inside the focused game window
void PostClose();            // WM_CLOSE to the game window: the run ends
void InstallCrashHandler();  // a crash writes its place to the log
uint32_t ThreadId();
uint64_t TickMs();           // GetTickCount64

}  // namespace plat
