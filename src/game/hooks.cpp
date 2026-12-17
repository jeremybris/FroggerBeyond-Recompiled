// Hooks for Frogger Beyond's default.xbe (USA, title 4B4E0013, XDK 4831).
#include <cstdlib>

#include "app/app.h"
#include <cmath>

#include "core/log.h"
#include "cpu/x86_context.h"
#include "kernel/kernel.h"
#include "xdk/d3d8.h"

// XapiInitProcess (0x12CABC): the Xbox drive authentication (0x12C9CD, SCSI pass-through 0x4D014) fails on a PC, which
// on the console ends in XapiBootToDash (0x12CB23 -> 0x12CB6E). Startup continues at 0x12CB28 instead, so XAPI maps
// its drives and finishes its own initialisation.
bool Frogger_DiscCheckFailed(X86Context& ctx, uint8_t* base) {
    (void)ctx;
    (void)base;
    LOGI("frogger: no Xbox drive, continuing XAPI startup");
    return true;
}

// GameInfo::init. The console shows one frame per vertical blank (60 a second) and parts of the game step once per
// frame, not by elapsed time: the water's foam rings grow by a factor each frame, so at 144 frames a second they
// spread into a white film over the whole level. One blank per Swap keeps the console's pace.
void Frogger_WidescreenInit();  // widescreen.cpp
//
// [graphics] fps_cap (the settings menu's "Frame rate cap"): 60 and 30 are paced by the emulated blank (one or two a
// frame), as the console's own; anything else lets go of the blank and uses the host's frame cap (0: no limit). Above
// 60 the particle hooks below keep the water's ripples as they are at 60; anything else that steps once a frame
// would still run fast there.
uint32_t g_frogger_fps_cap = 60;
void Frogger_ApplyFpsCap() {
    const uint32_t f = g_frogger_fps_cap;
    d3d::g_swap_blanks = f == 60 ? 1 : f == 30 ? 2 : 0;
    app::Get().fps_cap = (f == 60 || f == 30) ? 0 : f;
}
void Frogger_ApplyLanguage();  // src/common/language.cpp
void Frogger_LanguageInit();
void Frogger_SettingChanged(const cfg::Desc& d) {
    (void)d;
    Frogger_ApplyFpsCap();
    Frogger_ApplyLanguage();
}
void Frogger_Init() {
    Frogger_LanguageInit();
    Frogger_ApplyFpsCap();
    Frogger_WidescreenInit();
}

// Story Mode's start (0xD5B30) plays the intro movie S01Final.wmv before the first level. With [game] skip_intro
// (the settings menu's "Skip opening cutscene", on by default) a new game goes straight to the level; off plays it as
// the console does. Read each time Story Mode starts, so the menu's switch counts at once. The story movies between
// worlds (0xCC082) and the ending (0xC9D93) are left alone.
bool g_frogger_skip_intro = true;
bool Frogger_SkipIntroMovie(X86Context& ctx, uint8_t* base) {
    (void)ctx;
    (void)base;
    if (!g_frogger_skip_intro) return false;
    LOGI("frogger: intro movie skipped");
    return true;
}

// The particle systems' per-particle step (0x4B3D0, the ripples on the water among them) grows a particle's size by
//   size += (rate - 1) * size * dt * 50        (0x4B5D9..0x4B680, x and y; dt in seconds, the emitter's +0xC8)
// once a frame: compound growth, so the more frames a second the bigger it gets (ripples at rate 2: x1.83 a frame at
// 60, x2.0 over the same time at 120, 16 times the size after half a second: the white haze over the level above 60
// frames a second). Here the factor a 60th of a second gives on the console is raised to the time that passed, so a
// particle is the same size after the same time at any frame rate; at 60 it is the console's own sum.
bool Frogger_ParticleGrow(X86Context& ctx, uint8_t* base) {
    (void)base;
    const uint32_t em = kernel::R32(ctx.ebp + 8), i = kernel::R32(ctx.ebp + 0xC);
    const uint32_t p = kernel::R32(em + 0x94) + i * 0x3C;
    const float dt = kernel::G<float>(em + 0xC8);
    auto grow = [&](uint32_t size_at, uint32_t rate_at) {
        const float k = (kernel::G<float>(em + rate_at) - 1.0f) * 50.0f, s = kernel::G<float>(p + size_at);
        const float f60 = 1.0f + k / 60.0f;
        // a shrinking past nothing in one step (f60 <= 0) has no power: the game's own sum
        kernel::G<float>(p + size_at) = f60 > 0.0f && dt > 0.0f ? s * std::pow(f60, dt * 60.0f) : s + k * s * dt;
    };
    grow(0x1C, 0x1C);
    grow(0x18, 0x14);
    return true;
}

// A particle fades by   alpha -= (int)(fade * dt * 20)   once a frame (fade: the signed byte at +0x30; 0x4AD18, 0x4AE3C
// and 0x4BBF3), cut to a whole number: with a slow fade and a short frame the step is 0, so above 60 frames a second
// the water's ripples never faded out, lived on and grew without end: the white haze over the level. The fade is
// taken in the console's own steps instead: for each 60th of a second that has passed, what the console's frame of 16
// or 17 ms (its millisecond clock: 16, 17, 17) would have taken; the time left over waits for the next frame. At 60
// frames a second that is one step a frame, as on the console.
#include <unordered_map>
static int Frogger_FadeSteps(X86Context& ctx, uint32_t site) {
    struct State { float time = 0; uint32_t steps = 0; };
    static std::unordered_map<uint64_t, State> states;
    const uint32_t em = kernel::R32(ctx.ebp + 8), i = kernel::R32(ctx.ebp + 0xC);
    const uint32_t p = kernel::R32(em + 0x94) + i * 0x3C;
    const int fade = kernel::G<int8_t>(p + 0x30);
    State& st = states[(uint64_t(p) << 2) | site];
    st.time += kernel::G<float>(em + 0xC8);
    if (st.time > 0.25f) st.time = 0.25f;  // a long stall: not a burst of steps
    int total = 0;
    const float step = 1.0f / 60.0f;
    while (st.time >= step) {
        st.time -= step;
        total += int(float(fade) * (st.steps++ % 3 ? 0.017f : 0.016f) * 20.0f);
    }
    return total;
}
bool Frogger_ParticleFadeA(X86Context& ctx, uint8_t* base) {
    (void)base;
    ctx.eax = uint32_t(int32_t(int16_t(Frogger_FadeSteps(ctx, 0))));
    return true;
}
bool Frogger_ParticleFadeB(X86Context& ctx, uint8_t* base) {
    (void)base;
    ctx.eax = uint32_t(int32_t(int16_t(Frogger_FadeSteps(ctx, 1))));
    return true;
}
// The colour routine (0x4BB70) works out the same step once as a float at [ebp-8] (0x4BBF3..0x4BC04) and uses it,
// cut to a whole number, for the alpha and for each colour channel it fades (0x4BC14..0x4BF92). The stepped value
// goes there instead, so the colours change by elapsed time as the alpha does.
bool Frogger_ParticleFadeC(X86Context& ctx, uint8_t* base) {
    (void)base;
    kernel::G<float>(ctx.ebp - 8) = float(Frogger_FadeSteps(ctx, 2));
    return true;
}
