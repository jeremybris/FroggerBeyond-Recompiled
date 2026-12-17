// Frogger Beyond: the language. An Xbox game asks the console which language its owner set in the dashboard
// (XGetLanguage: the kernel's XC_LANGUAGE setting) and shows that one when the disc has it. Here [game] language
// stands in for the dashboard: the ten most spoken languages, the ones the console knew passed on as its own number
// and the rest (the console had no number for them) as English.
//
// The USA release this port is made from has XGetLanguage (0x128AB5) linked in and never calls it, and its disc has
// English text only: until a language pack or another release's text is added, every choice plays in English.
//
// The first start (a settings file without the key) takes the computer's own language and writes it down; from then
// on only the player changes it.
#include <cstdlib>
#include <cstring>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <toml++/toml.hpp>

#include "app/app.h"
#include "core/log.h"
#include "kernel/kernel.h"

namespace {

struct Language {
    const char* word;    // as the settings file writes it
    const char* label;   // as the menu shows it
    const char* locale;  // the start of the computer's locale name: "pt" of pt-BR
    uint32_t console;    // the Xbox dashboard's number for it; 0 where it had none
};
// by speakers worldwide; the console's numbers: 1 English, 2 Japanese, 3 German, 4 French, 5 Spanish, 6 Italian,
// 7 Korean, 8 Chinese, 9 Portuguese
const Language kLanguages[] = {
    {"english", "English", "en", 1},       {"chinese", "Chinese", "zh", 8}, {"hindi", "Hindi", "hi", 0},
    {"spanish", "Spanish", "es", 5},       {"french", "French", "fr", 4},   {"arabic", "Arabic", "ar", 0},
    {"bengali", "Bengali", "bn", 0},       {"portuguese", "Portuguese", "pt", 9},
    {"russian", "Russian", "ru", 0},       {"urdu", "Urdu", "ur", 0},
};

// the computer's language as a locale name: "en-US", "pt_BR.UTF-8"; empty when it says none
std::string ComputerLocale() {
#ifdef _WIN32
    // the language Windows itself is shown in, before the regional format
    wchar_t names[256] = {};
    ULONG count = 0, size = 256;
    if (GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, names, &size) && count && names[0]) {
        std::string out;
        for (const wchar_t* p = names; *p; ++p) out += char(*p < 128 ? *p : '?');
        return out;
    }
    wchar_t name[LOCALE_NAME_MAX_LENGTH] = {};
    if (GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH)) {
        std::string out;
        for (const wchar_t* p = name; *p; ++p) out += char(*p < 128 ? *p : '?');
        return out;
    }
    return {};
#else
    for (const char* var : {"LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"})
        if (const char* v = std::getenv(var); v && *v && std::strcmp(v, "C") != 0 && std::strcmp(v, "POSIX") != 0)
            return v;  // LANGUAGE is a list ("pt_BR:en"): its first entry is the one read below
    return {};
#endif
}

const Language& FromLocale(const std::string& locale) {
    std::string start;
    for (char c : locale) {
        if (c == '-' || c == '_' || c == '.' || c == ':' || c == '@') break;
        start += char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    }
    for (const Language& l : kLanguages)
        if (start == l.locale) return l;
    return kLanguages[0];
}

const Language& Chosen(const std::string& word) {
    for (const Language& l : kLanguages)
        if (word == l.word) return l;
    return kLanguages[0];
}

bool g_first_start = false;

}  // namespace

// [game] language. Starts as the computer's language, so that is also what the menu's Default goes back to.
std::string g_frogger_language = FromLocale(ComputerLocale()).word;

std::vector<const char*> Frogger_LanguageWords() {
    std::vector<const char*> v;
    for (const Language& l : kLanguages) v.push_back(l.word);
    return v;
}
std::vector<const char*> Frogger_LanguageLabels() {
    std::vector<const char*> v;
    for (const Language& l : kLanguages) v.push_back(l.label);
    return v;
}

// kGame.load: the settings file as read (empty on a first start). Without the key this is the first start with
// the setting: the computer's language stays, and Frogger_LanguageInit writes it down.
void Frogger_LanguageLoad(const void* table) {
    const toml::table& t = *static_cast<const toml::table*>(table);
    g_first_start = !t["game"]["language"].is_string();
}

// the console's language as the game will be told; said again when the menu changes it
void Frogger_ApplyLanguage() {
    const Language& l = Chosen(g_frogger_language);
    kernel::SetConsoleLanguage(l.console ? l.console : 1);
    static std::string said;
    if (said == l.word) return;
    said = l.word;
    if (l.console)
        LOGR("language: %s (console language %u)", l.label, l.console);
    else
        LOGR("language: %s (the console had no such language: the game is told English)", l.label);
}

void Frogger_LanguageInit() {
    if (g_first_start) {
        std::string locale = ComputerLocale();
        LOGR("language: first start, the computer's language is %s: %s", locale.empty() ? "not set" : locale.c_str(),
             Chosen(g_frogger_language).label);
        app::Save();  // from now on the file says, whatever the computer's language becomes
    }
    Frogger_ApplyLanguage();
}
