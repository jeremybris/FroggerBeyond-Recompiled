#pragma once
// Linux: the Win32 names the shared runtime and game sources use, on what Linux has (linux/platform_linux.cpp).
// Only what those sources touch; nothing here pretends to be Windows.
#include <chrono>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>
#include <string>
#include <thread>

#include "platform_linux.h"

typedef long HRESULT;
typedef void* HANDLE;
typedef void* HMODULE;
typedef void* HINSTANCE;
typedef void* HWND;
typedef void* HCURSOR;
typedef void* HMONITOR;
typedef void* HRAWINPUT;
typedef const wchar_t* PCWSTR;
typedef const wchar_t* LPCWSTR;
typedef unsigned int UINT;
typedef int BOOL;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef uint16_t WORD;
typedef uint8_t BYTE;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;
typedef intptr_t LONG_PTR;
typedef uint64_t ULONGLONG;
#define WINAPI
#define CALLBACK
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef MAX_PATH
#define MAX_PATH 4096
#endif
#define CP_UTF8 65001
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)

struct RECT { LONG left, top, right, bottom; };
struct POINT { LONG x, y; };
union LARGE_INTEGER { int64_t QuadPart; };

inline HMODULE GetModuleHandleW(const wchar_t*) { return nullptr; }
inline void* GetProcAddress(HMODULE, const char*) { return nullptr; }
inline HANDLE GetCurrentThread() { return nullptr; }
inline DWORD GetCurrentThreadId() { return plat::ThreadId(); }
inline DWORD GetLastError() { return DWORD(errno); }
enum { THREAD_PRIORITY_BELOW_NORMAL = -1, THREAD_PRIORITY_NORMAL = 0, THREAD_PRIORITY_ABOVE_NORMAL = 1 };
inline BOOL SetThreadPriority(HANDLE, int) { return TRUE; }  // left to the scheduler
#define _stricmp strcasecmp
struct SYSTEMTIME { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; };
void GetLocalTime(SYSTEMTIME* st);
inline HANDLE GetCurrentProcess() { return nullptr; }
inline BOOL TerminateProcess(HANDLE, UINT code) { std::_Exit(int(code)); }
[[noreturn]] inline void ExitProcess(UINT code) { std::_Exit(int(code)); }

// time
inline uint64_t GetTickCount64() { return plat::TickMs(); }
inline void Sleep(DWORD ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
inline BOOL QueryPerformanceCounter(LARGE_INTEGER* v) {
    v->QuadPart = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    return TRUE;
}
inline BOOL QueryPerformanceFrequency(LARGE_INTEGER* v) {
    v->QuadPart = 1000000000;
    return TRUE;
}

// text and files: paths here are UTF-8, wide strings are UTF-32
inline int WideCharToMultiByte(UINT, DWORD, const wchar_t* w, int wn, char* out, int cap, const char*, BOOL*) {
    std::string s = wn < 0 ? plat::Utf8(w) : plat::Utf8(std::wstring(w, size_t(wn)));
    int n = int(s.size()) + (wn < 0 ? 1 : 0);  // -1 counts the terminator, as Windows does
    if (!out || cap <= 0) return n;
    int c = n < cap ? n : cap;
    std::memcpy(out, s.c_str(), size_t(c));
    return c;
}
inline int MultiByteToWideChar(UINT, DWORD, const char* s, int sn, wchar_t* out, int cap) {
    std::wstring w = plat::Wide(sn < 0 ? std::string(s) : std::string(s, size_t(sn)));
    int n = int(w.size()) + (sn < 0 ? 1 : 0);
    if (!out || cap <= 0) return n;
    int c = n < cap ? n : cap;
    std::memcpy(out, w.c_str(), size_t(c) * sizeof(wchar_t));
    return c;
}
inline FILE* _wfopen(const wchar_t* path, const wchar_t* mode) { return std::fopen(plat::Utf8(path).c_str(), plat::Utf8(mode).c_str()); }
// std::filesystem::path::c_str() is narrow here: the same call sites pass it with a wide mode
inline FILE* _wfopen(const char* path, const wchar_t* mode) { return std::fopen(path, plat::Utf8(mode).c_str()); }
enum { MOVEFILE_REPLACE_EXISTING = 1, MOVEFILE_COPY_ALLOWED = 2, MOVEFILE_WRITE_THROUGH = 8 };
inline BOOL MoveFileExW(const wchar_t* from, const wchar_t* to, DWORD) {
    return std::rename(plat::Utf8(from).c_str(), plat::Utf8(to).c_str()) == 0;
}
inline BOOL MoveFileExW(const char* from, const char* to, DWORD) { return std::rename(from, to) == 0; }

// window messages and keys: linux/main_linux.cpp sends the window's SDL events on under these names
enum : uint32_t {
    WM_CREATE = 0x0001, WM_ACTIVATE = 0x0006, WM_CLOSE = 0x0010, WM_SETCURSOR = 0x0020, WM_INPUT = 0x00FF,
    WM_KEYDOWN = 0x0100, WM_KEYUP = 0x0101, WM_SYSKEYDOWN = 0x0104, WM_SYSKEYUP = 0x0105, WM_SYSCOMMAND = 0x0112,
    WM_MOUSEMOVE = 0x0200, WM_LBUTTONDOWN = 0x0201, WM_LBUTTONUP = 0x0202, WM_RBUTTONDOWN = 0x0204, WM_RBUTTONUP = 0x0205,
    WM_MBUTTONDOWN = 0x0207, WM_MBUTTONUP = 0x0208, WM_MOUSEWHEEL = 0x020A, WM_XBUTTONDOWN = 0x020B, WM_XBUTTONUP = 0x020C,
};
enum { WA_INACTIVE = 0, WA_ACTIVE = 1, HTCLIENT = 1, XBUTTON1 = 1, XBUTTON2 = 2, SC_KEYMENU = 0xF100 };
enum {
    VK_LBUTTON = 0x01, VK_RBUTTON = 0x02, VK_MBUTTON = 0x04, VK_XBUTTON1 = 0x05, VK_XBUTTON2 = 0x06,
    VK_BACK = 0x08, VK_TAB = 0x09, VK_RETURN = 0x0D, VK_SHIFT = 0x10, VK_CONTROL = 0x11, VK_MENU = 0x12, VK_ESCAPE = 0x1B,
    VK_SPACE = 0x20, VK_PRIOR = 0x21, VK_NEXT = 0x22, VK_LEFT = 0x25, VK_UP = 0x26, VK_RIGHT = 0x27, VK_DOWN = 0x28,
    VK_F1 = 0x70, VK_F3 = 0x72, VK_F7 = 0x76, VK_F8 = 0x77, VK_F9 = 0x78, VK_F10 = 0x79, VK_F11 = 0x7A, VK_F12 = 0x7B,
    VK_LSHIFT = 0xA0, VK_RSHIFT = 0xA1, VK_LCONTROL = 0xA2, VK_RCONTROL = 0xA3, VK_LMENU = 0xA4, VK_RMENU = 0xA5,
    VK_OEM_3 = 0xC0, VK_OEM_4 = 0xDB, VK_OEM_5 = 0xDC, VK_OEM_6 = 0xDD,
};
#define LOWORD(v) ((uint16_t)((uintptr_t)(v) & 0xFFFF))
#define HIWORD(v) ((uint16_t)(((uintptr_t)(v) >> 16) & 0xFFFF))
#define GET_WHEEL_DELTA_WPARAM(wp) ((short)HIWORD(wp))
#define GET_XBUTTON_WPARAM(wp) (HIWORD(wp))
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#define MAKEINTRESOURCEW(i) ((const wchar_t*)(uintptr_t)(uint16_t)(i))
inline HCURSOR LoadCursorW(void*, const wchar_t*) { return nullptr; }
inline HCURSOR SetCursor(HCURSOR) { return nullptr; }
inline short GetAsyncKeyState(int vk) { return plat::KeyDown(uint32_t(vk)) ? short(0x8000) : short(0); }
inline short GetKeyState(int vk) { return GetAsyncKeyState(vk); }
// the only message the shared code posts is WM_CLOSE to the game window: the run ends
inline BOOL PostMessageW(HWND, UINT msg, WPARAM, LPARAM) {
    if (msg == WM_CLOSE) plat::PostClose();
    return TRUE;
}
#define WHEEL_DELTA 120
HWND GetForegroundWindow();  // the game window while it has the focus, else null
BOOL IsWindow(HWND);
BOOL GetClientRect(HWND, RECT* rc);

// message boxes (through SDL, linux/platform_linux.cpp)
enum : UINT {
    MB_OK = 0, MB_YESNO = 4, MB_ICONERROR = 0x10, MB_ICONWARNING = 0x30, MB_DEFBUTTON2 = 0x100, MB_TOPMOST = 0x40000,
    MB_SETFOREGROUND = 0x10000,
};
enum { IDOK = 1, IDYES = 6, IDNO = 7 };
int MessageBoxW(HWND, const wchar_t* text, const wchar_t* caption, UINT type);
