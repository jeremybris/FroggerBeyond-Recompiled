// Linux: stand ins for the Windows-only parts of the runtime (system information, crash dumps, Discord, the
// Direct3D 12 renderer and the vendor upscalers) and the helpers behind linux/compat/windows.h
#include "platform_linux.h"

#include <SDL3/SDL.h>
#include <execinfo.h>
#include <sched.h>
#include <sys/utsname.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>

#include <windows.h>

#include "app/app.h"
#include "core/log.h"
#include "gpu/backend.h"

namespace plat {

std::string Utf8(const std::wstring& w) {
    std::string s;
    for (wchar_t wc : w) {
        uint32_t c = uint32_t(wc);
        if (c < 0x80) s += char(c);
        else if (c < 0x800) s += char(0xC0 | c >> 6), s += char(0x80 | (c & 0x3F));
        else if (c < 0x10000) s += char(0xE0 | c >> 12), s += char(0x80 | (c >> 6 & 0x3F)), s += char(0x80 | (c & 0x3F));
        else s += char(0xF0 | c >> 18), s += char(0x80 | (c >> 12 & 0x3F)), s += char(0x80 | (c >> 6 & 0x3F)), s += char(0x80 | (c & 0x3F));
    }
    return s;
}
std::string Utf8(const wchar_t* w) { return w ? Utf8(std::wstring(w)) : std::string(); }

std::wstring Wide(const std::string& s) {
    std::wstring w;
    for (size_t i = 0; i < s.size();) {
        uint8_t b = uint8_t(s[i]);
        uint32_t c = b;
        int n = b < 0x80 ? 0 : b < 0xE0 ? 1 : b < 0xF0 ? 2 : 3;
        if (n) c = b & (0x3F >> n);
        i++;
        for (; n && i < s.size(); n--, i++) c = c << 6 | (uint8_t(s[i]) & 0x3F);
        w += wchar_t(c);
    }
    return w;
}

namespace {
std::atomic<bool> g_keys[256];
std::atomic<int> g_mouse_dx{0}, g_mouse_dy{0};
}  // namespace

uint32_t VirtualKey(int sc) {
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) return uint32_t('A' + (sc - SDL_SCANCODE_A));
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) return uint32_t('1' + (sc - SDL_SCANCODE_1));
    if (sc == SDL_SCANCODE_0) return '0';
    if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F12) return uint32_t(0x70 + (sc - SDL_SCANCODE_F1));
    if (sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_9) return uint32_t(0x61 + (sc - SDL_SCANCODE_KP_1));
    switch (sc) {
        case SDL_SCANCODE_SPACE: return 0x20;
        case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return 0x0D;
        case SDL_SCANCODE_ESCAPE: return 0x1B;
        case SDL_SCANCODE_TAB: return 0x09;
        case SDL_SCANCODE_BACKSPACE: return 0x08;
        case SDL_SCANCODE_CAPSLOCK: return 0x14;
        case SDL_SCANCODE_LSHIFT: return 0xA0;
        case SDL_SCANCODE_RSHIFT: return 0xA1;
        case SDL_SCANCODE_LCTRL: return 0xA2;
        case SDL_SCANCODE_RCTRL: return 0xA3;
        case SDL_SCANCODE_LALT: return 0xA4;
        case SDL_SCANCODE_RALT: return 0xA5;
        case SDL_SCANCODE_UP: return 0x26;
        case SDL_SCANCODE_DOWN: return 0x28;
        case SDL_SCANCODE_LEFT: return 0x25;
        case SDL_SCANCODE_RIGHT: return 0x27;
        case SDL_SCANCODE_INSERT: return 0x2D;
        case SDL_SCANCODE_DELETE: return 0x2E;
        case SDL_SCANCODE_HOME: return 0x24;
        case SDL_SCANCODE_END: return 0x23;
        case SDL_SCANCODE_PAGEUP: return 0x21;
        case SDL_SCANCODE_PAGEDOWN: return 0x22;
        case SDL_SCANCODE_KP_0: return 0x60;
        case SDL_SCANCODE_KP_MULTIPLY: return 0x6A;
        case SDL_SCANCODE_KP_PLUS: return 0x6B;
        case SDL_SCANCODE_KP_MINUS: return 0x6D;
        case SDL_SCANCODE_KP_PERIOD: return 0x6E;
        case SDL_SCANCODE_KP_DIVIDE: return 0x6F;
        case SDL_SCANCODE_MINUS: return 0xBD;
        case SDL_SCANCODE_EQUALS: return 0xBB;
        case SDL_SCANCODE_COMMA: return 0xBC;
        case SDL_SCANCODE_PERIOD: return 0xBE;
        case SDL_SCANCODE_SLASH: return 0xBF;
        case SDL_SCANCODE_SEMICOLON: return 0xBA;
        case SDL_SCANCODE_APOSTROPHE: return 0xDE;
        case SDL_SCANCODE_GRAVE: return 0xC0;
        case SDL_SCANCODE_LEFTBRACKET: return 0xDB;
        case SDL_SCANCODE_BACKSLASH: return 0xDC;
        case SDL_SCANCODE_RIGHTBRACKET: return 0xDD;
        default: return 0;
    }
}

void SetKey(uint32_t vk, bool down) {
    if (vk < 256) g_keys[vk] = down;
}
void ClearKeys() {
    for (auto& k : g_keys) k = false;
}
bool KeyDown(uint32_t vk) {
    switch (vk) {  // the either-side keys
        case 0x10: return g_keys[0xA0] || g_keys[0xA1];
        case 0x11: return g_keys[0xA2] || g_keys[0xA3];
        case 0x12: return g_keys[0xA4] || g_keys[0xA5];
        default: return vk < 256 && g_keys[vk];
    }
}
void AddMouseMotion(float dx, float dy) {
    g_mouse_dx += int(dx);
    g_mouse_dy += int(dy);
}
void TakeMouseMotion(int& dx, int& dy) {
    dx = g_mouse_dx.exchange(0);
    dy = g_mouse_dy.exchange(0);
}

uint64_t TickMs() {
    using namespace std::chrono;
    return uint64_t(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

namespace {
void OnCrash(int sig) {
    void* frames[48];
    int n = backtrace(frames, 48);
    LOGE("crash: signal %d (%s)", sig, strsignal(sig));
    if (char** names = backtrace_symbols(frames, n))
        for (int i = 0; i < n; i++) LOGE("  %s", names[i]);
    logx::Flush();
    std::signal(sig, SIG_DFL);
    raise(sig);
}
}  // namespace

void InstallCrashHandler() {
    for (int sig : {SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE}) std::signal(sig, OnCrash);
}

}  // namespace plat

namespace app {


void LogSystem() {
    utsname u{};
    uname(&u);
    std::string distro;
    std::ifstream os("/etc/os-release");
    for (std::string line; std::getline(os, line);)
        if (line.rfind("PRETTY_NAME=", 0) == 0) {
            distro = line.substr(12);
            distro.erase(std::remove(distro.begin(), distro.end(), '"'), distro.end());
        }
    std::string cpu;
    std::ifstream ci("/proc/cpuinfo");
    for (std::string line; std::getline(ci, line);)
        if (line.rfind("model name", 0) == 0) {
            cpu = line.substr(line.find(':') + 2);
            break;
        }
    LOGR("%s", kGame.version ? kGame.version : "");
    LOGR("OS: %s (Linux %s)", distro.c_str(), u.release);
    LOGR("CPU: %s, %ld threads", cpu.c_str(), sysconf(_SC_NPROCESSORS_ONLN));
    LOGR("Memory: %ld MB", long(sysconf(_SC_PHYS_PAGES)) * long(sysconf(_SC_PAGE_SIZE)) / (1024 * 1024));
    LogSettings();
}

// one core for [system] one_core: the one this thread is on now
uint64_t OneCoreMask() {
    int cpu = sched_getcpu();
    return cpu >= 0 && cpu < 64 ? 1ull << cpu : 1;
}

}  // namespace app

namespace discord {
void Start() {}
}  // namespace discord

namespace gpu {
// no Direct3D 12 here: every request gets the Vulkan renderer
std::unique_ptr<Backend> CreateD3D12Backend() { return CreateVulkanBackend(); }
}  // namespace gpu

// linux/compat/windows.h
#include "vk_window.h"

BOOL IsWindow(HWND) { return plat::WindowAlive(); }
BOOL GetClientRect(HWND, RECT* rc) {
    int w = 0, h = 0;
    plat::WindowPixels(w, h);
    *rc = {0, 0, w, h};
    return TRUE;
}
int MessageBoxW(HWND, const wchar_t* text, const wchar_t* caption, UINT type) {
    std::string t = plat::Utf8(text), c = plat::Utf8(caption);
    if (app::Args().no_dialogs) return (type & MB_YESNO) ? IDNO : IDOK;
    if (!(type & MB_YESNO)) {
        SDL_ShowSimpleMessageBox((type & MB_ICONERROR) ? SDL_MESSAGEBOX_ERROR : SDL_MESSAGEBOX_WARNING, c.c_str(), t.c_str(), nullptr);
        return IDOK;
    }
    const SDL_MessageBoxButtonData buttons[] = {{SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, IDNO, "No"}, {0, IDYES, "Yes"}};
    SDL_MessageBoxData d{};
    d.flags = SDL_MESSAGEBOX_WARNING;
    d.title = c.c_str();
    d.message = t.c_str();
    d.numbuttons = 2;
    d.buttons = buttons;
    int hit = IDNO;
    if (!SDL_ShowMessageBox(&d, &hit)) return IDNO;
    return hit;
}

namespace plat {
bool MouseOverWindow() {
    auto* w = static_cast<SDL_Window*>(app::Window());
    return w && app::Focused() && SDL_GetMouseFocus() == w;
}
}  // namespace plat

// the screens (runtime/app/settings.cpp has Windows' own): the main one, at the desktop's size; the picture is the
// window's own size once it is up, whatever the compositor made it
namespace app {
const std::vector<std::string>& ScreenNames() {
    static const std::vector<std::string> names{"main"};
    return names;
}
void* ScreenMonitor() { return nullptr; }
Mode Desktop() {
    if (SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        if (const SDL_DisplayMode* m = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay()))
            return {uint32_t(m->w * m->pixel_density), uint32_t(m->h * m->pixel_density)};
    }
    return {1280, 720};
}
Mode Output() {
    int w = 0, h = 0;
    plat::WindowPixels(w, h);
    if (w > 0 && h > 0) return {uint32_t(w), uint32_t(h)};
    const Settings& s = Get();
    if (s.width && s.height) return {s.width, s.height};
    return Desktop();
}
}  // namespace app

#include <ctime>
#include <sys/syscall.h>

namespace plat {
uint32_t ThreadId() { return uint32_t(syscall(SYS_gettid)); }
}  // namespace plat

void GetLocalTime(SYSTEMTIME* st) {
    timespec ts{};
    clock_gettime(CLOCK_REALTIME, &ts);
    tm t{};
    localtime_r(&ts.tv_sec, &t);
    *st = {WORD(t.tm_year + 1900), WORD(t.tm_mon + 1), WORD(t.tm_wday), WORD(t.tm_mday), WORD(t.tm_hour), WORD(t.tm_min),
           WORD(t.tm_sec), WORD(ts.tv_nsec / 1000000)};
}
HWND GetForegroundWindow() { return app::Focused() ? app::Window() : nullptr; }
