// Linux: the host in place of runtime/app/main.cpp. An SDL3 window, its events handed on as the Win32 messages
// the shared code (the in-game menu, the keyboard, a game's own message hook) already reads; the command line and
// folders as on Windows.
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>

#include <windows.h>  // linux/compat: the message and key names

#include "app/app.h"
#include "core/diag.h"
#include "core/input.h"
#include "core/log.h"
#include "gpu/backend.h"
#include "image_symbols.h"
#include "kernel/kernel.h"
#include "platform_linux.h"
#include "xdk/netplay.h"

namespace app {

std::atomic<int64_t> g_snapshot_ms{0};

namespace {
SDL_Window* g_window = nullptr;
int g_argc = 0;
char** g_argv = nullptr;
uint32_t g_quit_event = 0;
}  // namespace

void SnapshotDone() {}

std::filesystem::path ExeDir() {
    static const std::filesystem::path dir = [] {
        std::error_code ec;
        std::filesystem::path p = std::filesystem::read_symlink("/proc/self/exe", ec);
        return ec ? std::filesystem::current_path() : p.parent_path();
    }();
    return dir;
}

const CommandLine& Args() {
    static const CommandLine c = [] {
        CommandLine c;
        for (int i = 1; i < g_argc; i++) {
            std::string a = g_argv[i];
            // --game=<path> as well as --game <path>: a launcher leaves a whole argument out when it has no value
            std::string inl;
            bool has_inl = false;
            if (size_t eq = a.find('='); a.rfind("--", 0) == 0 && eq != std::string::npos) {
                inl = a.substr(eq + 1);
                a.resize(eq);
                has_inl = true;
            }
            auto next = [&]() -> std::filesystem::path {
                if (has_inl) return std::filesystem::path(inl);
                return i + 1 < g_argc ? std::filesystem::path(g_argv[++i]) : std::filesystem::path();
            };
            if (a == "--game") c.game = next();
            else if (a == "--data") c.data = next();
            else if (a == "--config") c.config = next();
            else if (a == "--textures") c.textures = next();
            else if (a == "--log") c.log = next();
            else if (a == "--saves") c.saves = next();
            else if (a == "--shader-cache") c.shader_cache = next();
            else if (a == "--screenshots") c.screenshots = next();
            else if (a == "--instance") c.instance = std::max(0, std::min(8, std::atoi(next().c_str())));
            else if (a == "--no-dialogs") c.no_dialogs = true;
            else if (a == "--any-release") c.any_release = true;
            else if (a == "--launcher") c.launcher = true;
            else if (a == "--version") c.version = true;
            else if (a == "--describe-settings") c.describe = true;
        }
        if (c.data.empty())
            if (const char* env = std::getenv("RECOMPLAUNCHER_DATA"); env && *env) c.data = env;
        // relative paths are taken from where the launcher started us
        std::error_code ec;
        for (auto* p : {&c.game, &c.config, &c.textures, &c.log, &c.saves, &c.shader_cache, &c.screenshots, &c.data})
            if (!p->empty()) *p = std::filesystem::absolute(*p, ec);
        // one data folder: each kind of file the game writes goes to its place in it
        if (!c.data.empty()) {
            std::filesystem::create_directories(c.data, ec);
            if (c.config.empty()) c.config = c.data / kGame.settings;
            if (c.log.empty()) c.log = c.data / "logs" / (std::string(kGame.log) + ".log");
            if (c.saves.empty()) c.saves = c.data / "hdd";
            if (c.shader_cache.empty()) c.shader_cache = c.data / "cache" / "shadercache";
            if (c.screenshots.empty()) c.screenshots = c.data / "Screenshots";
        }
        return c;
    }();
    return c;
}

int Instance() { return Args().instance; }
std::filesystem::path TextureDir() { return Args().textures.empty() ? ExeDir() / "textures" : Args().textures; }
std::filesystem::path LogFolder() { return Args().log.empty() ? ExeDir() / "logs" : Args().log.parent_path(); }
std::filesystem::path SavesDir() {
    if (auto p = netplay::SessionSaves(); !p.empty()) return p;
    std::filesystem::path base = !Args().saves.empty() ? Args().saves : ExeDir() / "hdd";
    if (Instance() > 1) base += std::to_string(Instance());
    return base;
}
std::filesystem::path ScreenshotDir() { return Args().screenshots.empty() ? ExeDir() / "Screenshots" : Args().screenshots; }
std::filesystem::path ShaderCacheDir() { return Args().shader_cache.empty() ? ExeDir() / "shadercache" : Args().shader_cache; }

static std::atomic<int> g_exiting_with{-1};
std::atomic<int> g_quit_code{kExitOk};
int ExitingWith() { return g_exiting_with.load(); }

void Fail(int code, const std::wstring& message) {
    std::string narrow = plat::Utf8(message);
    LOGE("Exit (%d): %s", code, narrow.c_str());
    logx::Flush();
    std::fprintf(stderr, "%s\n", narrow.c_str());
    if (!Args().no_dialogs) {
        if (g_window) SDL_HideWindow(g_window);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, plat::Utf8(kGame.short_title).c_str(), narrow.c_str(), nullptr);
    }
    netplay::End();
    g_exiting_with = code;
    std::_Exit(code);
}

void* Window() { return g_window; }

std::recursive_mutex& UiLock() {
    static std::recursive_mutex m;
    return m;
}

// no splash and no handover between images here: the window is up from the start
bool OpenSplash() { return false; }
void SplashFirstFrame() {}
void CloseSplash() {}
void OpenGameWindow(bool) {}
bool StartHandover() { return false; }
bool HandingOver() { return false; }
void FinishHandover() {}
void NetplayStatus(const std::string& text) { LOGR("online co-op: %s", text.c_str()); }
bool NetplayCancelled() { return false; }
bool NetplayWindowless() { return true; }

bool FastForward() { return kernel::Speed() > 1; }

namespace {
std::atomic<bool> g_ff_on{false};
std::atomic<uint32_t> g_game_speed{1};
std::atomic<bool> g_game_speed_sound{false};
std::atomic<bool> g_speed_mutes{false};
}  // namespace

void SetGameSpeedSound(bool keep) { g_game_speed_sound = keep; }
bool SpeedMutes() { return g_speed_mutes.load(); }
void ToggleFastForward() {
    bool on = !g_ff_on.load();
    g_ff_on = on;
    LOGR("fast forward: %s", on ? "on" : "off");
}
void SetGameSpeed(uint32_t times) { g_game_speed = std::max(1u, std::min(8u, times)); }

void Pace() {
    using clock = std::chrono::steady_clock;
    static clock::time_point next = clock::now();
    // fast forward: F9 held in the game window (or pressed, with [system] fast_forward_toggle), as on Windows
    bool f9 = Focused() && (GetAsyncKeyState(VK_F9) & 0x8000);
    static bool f9_was = false;
    static bool toggle_was = Get().fast_forward_toggle;
    if (toggle_was && !Get().fast_forward_toggle && g_ff_on.load()) ToggleFastForward();
    toggle_was = Get().fast_forward_toggle;
    if (Get().fast_forward_toggle && f9 && !f9_was && !Paused()) ToggleFastForward();
    f9_was = f9;
    bool ff = g_ff_on.load() || (!Get().fast_forward_toggle && f9);
    uint32_t times = 1;
    if (!Paused()) {
        if (ff && !netplay::Active()) times = std::max(2u, std::min(8u, Get().fast_forward_speed));
        times = std::max(times, g_game_speed.load());
    }
    kernel::SetSpeed(times);
    g_speed_mutes = times > 1 && (!g_game_speed_sound.load() || (ff && !netplay::Active()));
    uint32_t cap = Get().fps_cap * times;
    auto now = clock::now();
    if (!cap) {
        next = now;
        return;
    }
    auto period = std::chrono::nanoseconds(1000000000ull / cap);
    next += period;
    if (next < now - period) next = now;
    // sleep to within a quarter millisecond, spin the rest
    auto until = next - std::chrono::microseconds(250);
    if (until > clock::now()) std::this_thread::sleep_until(until);
    while (clock::now() < next) std::this_thread::yield();
}

namespace {

// the window as the settings ask: borderless and fullscreen fill the screen (the desktop's own mode: the compositor
// scales, as under gamescope), windowed is a window of the output size
void ApplyDisplay() {
    const Settings& s = Get();
    if (s.display_mode == DisplayMode::Windowed) {
        Mode out = Output();
        SDL_SetWindowFullscreen(g_window, false);
        SDL_SetWindowBordered(g_window, true);
        SDL_SetWindowSize(g_window, int(out.width), int(out.height));
        SDL_SetWindowPosition(g_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    } else {
        SDL_SetWindowFullscreen(g_window, true);
    }
}

// the hotkeys main.cpp's window procedure has
void Hotkey(uint32_t vk) {
    if (vk == VK_OEM_5) gpu::g_screenshot = true;   // \: a screenshot
    if (vk == VK_F8) {
        bool off = !gpu::g_pack_off;
        gpu::g_pack_off = off;
        LOGR("texture packs %s (F8)", off ? "off" : "on");
    }
    if (vk == VK_F7) gpu::g_pack_pair = true;
    if (vk == VK_OEM_6) {
        static const char* const kNames[] = {"original", "film", "vivid", "dark fantasy"};
        uint32_t n = (gpu::g_colour_look + 1) % gpu::kColourLooks;
        gpu::g_colour_look = n;
        LOGR("colour look %s (])", kNames[n]);
    }
    if (vk == VK_OEM_4 && Get().sharpening) {
        bool off = !gpu::g_sharpen_off;
        gpu::g_sharpen_off = off;
        LOGR("sharpening %s ([)", off ? "off" : "on");
    }
}

// a message for the shared code: the menu first, then the game, then the host's own keys
void Message(uint32_t msg, uintptr_t wp, intptr_t lp) {
    if (intptr_t result = 0; OverlayMessage(g_window, msg, wp, lp, &result)) return;
    if (intptr_t result = 0; kGame.message && kGame.message(g_window, msg, wp, lp, &result)) return;
    if (msg == WM_KEYDOWN && !(lp & (1 << 30))) Hotkey(uint32_t(wp));
}

intptr_t MouseLp(float x, float y) { return intptr_t((uint32_t(int(y)) & 0xFFFF) << 16 | (uint32_t(int(x)) & 0xFFFF)); }

void Dispatch(const SDL_Event& e) {
    switch (e.type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
            uint32_t vk = plat::VirtualKey(e.key.scancode);
            if (!vk) break;
            bool down = e.type == SDL_EVENT_KEY_DOWN;
            plat::SetKey(vk, down);
            // Alt+Enter: between the window and the whole screen
            if (down && !e.key.repeat && vk == VK_RETURN && (e.key.mod & SDL_KMOD_ALT)) {
                SDL_SetWindowFullscreen(g_window, !(SDL_GetWindowFlags(g_window) & SDL_WINDOW_FULLSCREEN));
                break;
            }
            bool sys = (e.key.mod & SDL_KMOD_ALT) != 0 || vk == VK_F10;
            intptr_t lp = (e.key.repeat ? (1 << 30) : 0) | (down ? 0 : intptr_t(3) << 30);
            Message(down ? (sys ? WM_SYSKEYDOWN : WM_KEYDOWN) : (sys ? WM_SYSKEYUP : WM_KEYUP), vk, lp);
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            bool down = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
            uint32_t vk = 0, msg = 0;
            uintptr_t wp = 0;
            switch (e.button.button) {
                case SDL_BUTTON_LEFT: vk = VK_LBUTTON; msg = down ? WM_LBUTTONDOWN : WM_LBUTTONUP; break;
                case SDL_BUTTON_RIGHT: vk = VK_RBUTTON; msg = down ? WM_RBUTTONDOWN : WM_RBUTTONUP; break;
                case SDL_BUTTON_MIDDLE: vk = VK_MBUTTON; msg = down ? WM_MBUTTONDOWN : WM_MBUTTONUP; break;
                case SDL_BUTTON_X1: vk = VK_XBUTTON1; msg = down ? WM_XBUTTONDOWN : WM_XBUTTONUP; wp = uintptr_t(XBUTTON1) << 16; break;
                case SDL_BUTTON_X2: vk = VK_XBUTTON2; msg = down ? WM_XBUTTONDOWN : WM_XBUTTONUP; wp = uintptr_t(XBUTTON2) << 16; break;
            }
            if (!vk) break;
            plat::SetKey(vk, down);
            Message(msg, wp, MouseLp(e.button.x, e.button.y));
            break;
        }
        case SDL_EVENT_MOUSE_WHEEL:
            Message(WM_MOUSEWHEEL, uintptr_t(uint32_t(int(e.wheel.y * 120)) & 0xFFFF) << 16, MouseLp(e.wheel.mouse_x, e.wheel.mouse_y));
            break;
        case SDL_EVENT_MOUSE_MOTION:
            plat::AddMouseMotion(e.motion.xrel, e.motion.yrel);
            Message(WM_MOUSEMOVE, 0, MouseLp(e.motion.x, e.motion.y));
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            SetFocus(true);
            Message(WM_ACTIVATE, WA_ACTIVE, 0);
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            plat::ClearKeys();
            SetFocus(false);
            Message(WM_ACTIVATE, WA_INACTIVE, 0);
            break;
        default: break;
    }
}

}  // namespace
}  // namespace app

namespace plat {
// WM_CLOSE posted by the shared code (the menu's Quit, the game's own Exit): the event loop ends
void PostClose() {
    SDL_Event e{};
    e.type = app::g_quit_event ? app::g_quit_event : uint32_t(SDL_EVENT_QUIT);
    SDL_PushEvent(&e);
}
}  // namespace plat

int main(int argc, char** argv) {
    app::g_argc = argc;
    app::g_argv = argv;
    // a launcher's questions, answered before anything else starts
    if (app::Args().version) {
        std::printf("%s\n", app::kGame.version);
        return app::kExitOk;
    }
    if (app::Args().describe) {
        std::fputs(cfg::Describe(app::SettingsList(), app::kGame.presets).c_str(), stdout);
        return app::kExitOk;
    }
    std::string log = app::kGame.log;
    if (app::Instance() > 1) log += "-" + std::to_string(app::Instance());
    if (!app::Args().log.empty()) log = app::Args().log.stem().string();
    logx::Init(app::LogFolder().string(), log, false);
    plat::InstallCrashHandler();
    app::Load();
    if (app::kGame.init) app::kGame.init();
    app::LogSystem();

    app::GameFiles game;
    if (!app::FindGame(game)) return app::kExitNoGame;

    SDL_SetAppMetadata(plat::Utf8(app::kGame.title).c_str(), app::kGame.version, nullptr);
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS))
        app::Fail(app::kExitNoD3D12, L"No display to open a window on (" + plat::Wide(SDL_GetError()) + L").");
    LOGR("window: SDL %d.%d.%d on %s", SDL_VERSIONNUM_MAJOR(SDL_GetVersion()), SDL_VERSIONNUM_MINOR(SDL_GetVersion()),
         SDL_VERSIONNUM_MICRO(SDL_GetVersion()), SDL_GetCurrentVideoDriver());
    app::g_quit_event = SDL_RegisterEvents(1);
    app::Mode out = app::Output();
    std::string title = plat::Utf8(app::kGame.title);
    if (app::Instance()) title += " [" + std::to_string(app::Instance()) + "]";
    app::g_window = SDL_CreateWindow(title.c_str(), int(out.width), int(out.height),
                                     SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!app::g_window)
        app::Fail(app::kExitNoD3D12, L"The game window could not be opened: " + plat::Wide(SDL_GetError()) +
                                         L"\n\nThe game needs a graphics driver with Vulkan.");
    app::ApplyDisplay();
    SDL_SyncWindow(app::g_window);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    ImGui_ImplSDL3_InitForVulkan(app::g_window);
    app::OverlayInit();

    input::Init();
    ach::Start();
    if (app::kGame.window) app::kGame.window(app::g_window);
    if (app::Get().one_core) {
        uint64_t m = app::OneCoreMask();
        kernel::SetGuestAffinity(m);
        LOGR("system: the game's threads on one core (mask %llX)", (unsigned long long)m);
    }
    app::SetFocus(true);
    if (!kernel::Boot(std::move(game.xbe), IMAGE_XBE, game.dir.string(), app::SavesDir().string())) {
        if (kernel::g_boot_wrong_release)
            app::Fail(app::kExitWrongRelease, L"This copy of the game is a different version from the US release this port "
                                              L"was made from, so it can't start.");
        app::Fail(1, L"The game failed to start, see the log in the logs folder.");
    }

    for (SDL_Event e; SDL_WaitEvent(&e);) {
        if (e.type == SDL_EVENT_QUIT || e.type == app::g_quit_event || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) break;
        {
            std::lock_guard lock(app::UiLock());
            if (ImGui::GetCurrentContext()) ImGui_ImplSDL3_ProcessEvent(&e);
        }
        app::Dispatch(e);
    }
    ach::Flush();
    logx::Flush();
    kernel::Shutdown(app::g_quit_code.load());
    return app::g_quit_code.load();
}
