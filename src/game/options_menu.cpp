// Frogger Beyond: a fifth entry in the game's Options screen that opens the recomp's settings menu.
//
// COption (vtable 0x2BC878) lays out five label sprites (this + 0x658 + i * 0x50) from two tables: positions
// 0x2DABA0 and atlas rectangles 0x2DABC8 (Lives, Controller Setup, Audio Setup, Screen Adjustment, Exit). The Xbox
// release dropped Screen Adjustment: its init (0xE0360) sets sprite 3 a second time with Exit's rectangle
// (0xE0492..0xE04D0), its render (0xE1250) draws sprites 0-3 only, and its update (0xE06A0) wraps the selection
// (this + 0x284) at 3. The label is still in option_menu_xbox, so the entry is put back and opens the recomp menu:
//   0 Lives, 1 Controller Setup, 2 Audio Setup, 3 Screen Adjustment (recomp settings), 4 Exit.
// The label reads "Recomp Settings" through a texture pack file that replaces the atlas (textures/replace/recomp-menu,
// drawn by textures/make_label.py); without that file the entry shows the game's own "Screen Adjustment".
#include <cstdint>
#include <cstring>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "app/app.h"
#include "core/log.h"
#include "cpu/x86_context.h"
#include "kernel/kernel.h"

namespace {
constexpr uint32_t kSelection = 0x284;   // COption: the highlighted entry
constexpr uint32_t kSprite4 = 0x798;     // the fifth label sprite (0x658 + 4 * 0x50)
constexpr uint32_t kDrawSprite = 0x11B18;  // thiscall, no arguments
constexpr uint32_t kMoveSound = 0x1137A, kAcceptSound = 0x11055;
constexpr int kLast = 4;

// a guest call from the middle of a function: every register as it was afterwards
uint32_t Call(X86Context& ctx, uint32_t fn, uint32_t ecx = 0) {
    X86Context saved = ctx;
    ctx.ecx = ecx;
    uint32_t r = kernel::CallGuest(ctx, fn, {});
    ctx = saved;
    return r;
}
}  // namespace

// 0xE0492: sprite 3 would get Exit's rectangle; it keeps Screen Adjustment's, and sprite 4 is Exit one row down
bool Frogger_OptionKeepFifth(X86Context&, uint8_t*) { return true; }

// 0xE12AE, after sprite 3 is drawn: sprite 4 too
bool Frogger_OptionDrawFifth(X86Context& ctx, uint8_t*) {
    uint32_t self = kernel::R32(ctx.ebp - 4);
    Call(ctx, kDrawSprite, self + kSprite4);
    return false;
}

// 0xE07B1: up and down over five entries (the game's own code, 0xE07B1..0xE082A, wraps at 3)
bool Frogger_OptionMove(X86Context& ctx, uint8_t*) {
    uint32_t self = kernel::R32(ctx.ebp - 4), pressed = kernel::R32(ctx.ebp - 0xC);
    int sel = int(kernel::R32(self + kSelection));
    if (pressed & 1) {
        sel = sel <= 0 ? kLast : sel - 1;
        kernel::W32(self + kSelection, uint32_t(sel));
        Call(ctx, kMoveSound);
    }
    if (pressed & 2) {
        sel = sel >= kLast ? 0 : sel + 1;
        kernel::W32(self + kSelection, uint32_t(sel));
        Call(ctx, kMoveSound);
    }
    return true;
}

// 0xE08BD: A or Start on an entry. Screen Adjustment opens the recomp menu, Exit (now entry 4) leaves as entry 3
// did (state 0xB); the other entries are the game's own.
bool Frogger_OptionAccept(X86Context& ctx, uint8_t*) {
    uint32_t self = kernel::R32(ctx.ebp - 4), pressed = kernel::R32(ctx.ebp - 0xC);
    if (!(pressed & 0x1010)) return false;
    int sel = int(kernel::R32(self + kSelection));
    if (sel == 3) {
        Call(ctx, kAcceptSound);
        LOGI("frogger: Options > Screen Adjustment: the recomp menu");
        app::OpenOverlay();
        return true;
    }
    if (sel == kLast) {
        kernel::G<uint8_t>(self + 0xD) = 0xB;
        kernel::W32(self + 0x14, 0);
        Call(ctx, kAcceptSound);
        return true;
    }
    return false;
}

// 0xC801C, the main menu (update 0xC7780, state 0x15): YES to its Exit question, "Are you sure you would like to
// quit? All progress will be lost." On the console that went back to the title screen, as there was nowhere else to
// go; here it closes the game. The menu's own fade to the title screen starts behind it and is never seen.
bool Frogger_MainMenuQuit(X86Context&, uint8_t*) {
    LOGI("frogger: main menu > Exit > Yes: quitting");
    app::g_quit_code = app::kExitOk;
    PostMessageW(static_cast<HWND>(app::Window()), WM_CLOSE, 0, 0);
    return false;
}

// ---- the pause menu's Quit: a third answer that closes the game
//
// The game's question box (open 0xD68E0, update 0xD6B70) has `count` answers (this + 0x1C) with the highlighted one
// at this + 0x1D, their texts at this + 0x150 / 0x1B4 / 0x218 (YES, NO, RETRY), the question at this + 0x51, and
// the chosen answer at this + 0x27C (0xFF until one is). Pause > Quit opens it with two answers and the question
// at 0x2BC514, "Are you sure you would like to quit?": YES goes to the main menu. Here it gets a third.
namespace {
constexpr uint32_t kQuitQuestion = 0x2BC514;
constexpr uint32_t kBoxCount = 0x1C, kBoxQuestion = 0x51, kBoxThird = 0x218, kBoxAnswer = 0x27C;
constexpr char kDesktop[] = "QUIT TO DESKTOP";
}  // namespace

// 0xD69BC, the end of open: the quit question gets its third answer; NO stays the highlighted one
bool Frogger_QuitBoxOpen(X86Context& ctx, uint8_t*) {
    if (kernel::R32(ctx.ebp + 0xC) != kQuitQuestion) return false;
    uint32_t self = kernel::R32(ctx.ebp - 4);
    kernel::G<uint8_t>(self + kBoxCount) = 3;
    std::memcpy(&kernel::G<char>(self + kBoxThird), kDesktop, sizeof kDesktop);
    return false;
}

// 0xD6CD0, update, an answer was just chosen: the third one of the quit question closes the game. The box is told
// NO, so the pause menu behind it closes the box as it does for NO.
bool Frogger_QuitBoxAnswer(X86Context& ctx, uint8_t*) {
    uint32_t self = kernel::R32(ctx.ebp - 4);
    if (kernel::G<uint8_t>(self + kBoxAnswer) != 2 || kernel::G<uint8_t>(self + kBoxCount) != 3) return false;
    if (std::strcmp(&kernel::G<char>(self + kBoxQuestion), &kernel::G<char>(kQuitQuestion)) != 0 ||
        std::strcmp(&kernel::G<char>(self + kBoxThird), kDesktop) != 0)
        return false;
    kernel::G<uint8_t>(self + kBoxAnswer) = 1;
    LOGI("frogger: pause > Quit > Quit to desktop: quitting");
    app::g_quit_code = app::kExitOk;
    PostMessageW(static_cast<HWND>(app::Window()), WM_CLOSE, 0, 0);
    return false;
}
