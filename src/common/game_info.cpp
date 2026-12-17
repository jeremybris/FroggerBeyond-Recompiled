#include "app/app.h"

void Frogger_Init();  // src/game/hooks.cpp
extern bool g_frogger_skip_intro;  // src/game/hooks.cpp
extern uint32_t g_frogger_fps_cap;  // src/game/hooks.cpp
void Frogger_SettingChanged(const cfg::Desc& d);  // src/game/hooks.cpp
extern std::string g_frogger_language;                // src/common/language.cpp
std::vector<const char*> Frogger_LanguageWords();
std::vector<const char*> Frogger_LanguageLabels();
void Frogger_LanguageLoad(const void* table);

// what the runtime asks of the game; strings must be set, hooks may stay null
const app::GameInfo app::kGame = {
    .title = L"Frogger Beyond",               // window and splash
    .short_title = L"Frogger Beyond",               // message boxes
    .name = L"FroggerBeyond",                      // window classes, crash dumps, handover event
    .log = "frogger",                        // log file prefix
    .settings = "settings.toml",          // settings file beside the exe
    .version = "FroggerBeyond 0.1.7",   // --version
    .splash = L"splash",                  // optional splash.png or splash.bmp beside the exe
    .missing = L"Put the game in the assets folder: its disc image (.iso), or default.xbe with its folders beside it.",
    .images = {{"default.xbe", "FroggerBeyond"}},  // each recompiled xbe and its exe, for title launches
    .options = {{"game", "skip_intro", cfg::Type::Bool, "Skip opening cutscene",
                 "Starting Story Mode goes straight to the first level. Off plays the opening story movie first. "
                 "The story movies between worlds always play.",
                 &g_frogger_skip_intro},
                {"graphics", "fps_cap", cfg::Type::Choice, "Frame rate cap",
                 "The most frames a second the game draws. 60 is the console's own. Above 60 looks smoother; the game was "
                 "made for 60, so an effect may still behave a little differently there.",
                 nullptr, &g_frogger_fps_cap, nullptr, 0, 0, {"30", "60", "90", "120", "144", "165", "240", "0"}, nullptr,
                 nullptr, {"30", "60 (original)", "90", "120", "144", "165", "240", "Unlimited"}},
                {"game", "language", cfg::Type::Choice, "Language",
                 "The language the console is set to, as in the Xbox dashboard. It starts as your computer's language. "
                 "This release of the game has English only: the other languages are kept for a language pack.",
                 nullptr, nullptr, &g_frogger_language, 0, 0, Frogger_LanguageWords(), nullptr, nullptr,
                 Frogger_LanguageLabels()}},  // kept in the settings file
    .load = Frogger_LanguageLoad,         // reads more from the settings file's toml::table
    .save = nullptr,                      // writes more into it
    .init = Frogger_Init,                      // after the settings load, before the window and boot
    .loaded = nullptr,                    // image in memory, before its entry point runs
    .window = nullptr,                    // the game window is up
    .message = nullptr,                   // window messages first; true takes one
    .ui = nullptr,                        // ImGui drawing each frame
    .pad = nullptr,                       // changes a polled pad
    .rumble = nullptr,                    // changes a rumble before it is set
    .live_settings = {"graphics.widescreen", "game.skip_intro", "game.language", "graphics.fps_cap", "graphics.hdr", "graphics.hdr_paper_white",
                      "graphics.hdr_peak"},
    .setting_changed = Frogger_SettingChanged,  // the frame rate cap, at once
    .menu_theme = 1,                      // the settings menu in the look of the game's Options screen
    .menu_title = "Recomp Settings",      // as the Options entry that opens it
};
