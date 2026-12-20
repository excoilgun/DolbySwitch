#include "config.h"

#include <windows.h>
#include <algorithm>
#include <cwctype>
#include "dolby_store.h"
#include "strings.h"

namespace {

constexpr wchar_t kTemplate[] =
    L"; DolbySwitch settings. Edit, then restart DolbySwitch.\r\n"
    L"[General]\r\n"
    L"AutoMode=1\r\n"
    L"Notifications=1\r\n"
    L"; Menu language: auto (Windows language), en or fr\r\n"
    L"Language=auto\r\n"
    L"; Auto mode: Game while a game is in front, Music otherwise (Movie, Voice, Custom: manual only).\r\n"
    L"; It checks every PollMs and switches once the situation has lasted StableMs.\r\n"
    L"PollMs=2000\r\n"
    L"StableMs=4000\r\n"
    L"\r\n"
    L"[Apps]\r\n"
    L"; Comma-separated executable names. Games: always a game. NotGames: never a game.\r\n"
    L"; Example: Games=mygame.exe, otherGame.exe\r\n"
    L"Games=\r\n"
    L"NotGames=\r\n"
    L"\r\n"
    L"[State]\r\n"
    L"; Written by DolbySwitch: the last two profiles picked by hand, the profile applied at the\r\n"
    L"; last change and whether Auto mode picked it (0 = none, 1 = yes).\r\n"
    L"LastProfile=0\r\n"
    L"PreviousProfile=0\r\n"
    L"ActiveProfile=0\r\n"
    L"ActiveWasAuto=0\r\n";

std::wstring Get(const wchar_t* section, const wchar_t* key, const wchar_t* def) {
    wchar_t buf[2048];
    GetPrivateProfileStringW(section, key, def, buf, _countof(buf), Config::Path().c_str());
    return buf;
}

int GetInt(const wchar_t* section, const wchar_t* key, int def) {
    return static_cast<int>(GetPrivateProfileIntW(section, key, def, Config::Path().c_str()));
}

void Put(const wchar_t* section, const wchar_t* key, const std::wstring& value) {
    WritePrivateProfileStringW(section, key, value.c_str(), Config::Path().c_str());
}

// Values known to be on disk, so Save() only writes the keys that actually changed.
bool g_hasSaved = false;
bool g_autoMode = false, g_notifications = false;
int g_lastProfile = 0, g_previousProfile = 0, g_activeProfile = 0, g_activeWasAuto = 0;

std::vector<std::wstring> List(const wchar_t* key) {
    std::vector<std::wstring> out;
    std::wstring s = Get(L"Apps", key, L""), cur;
    for (wchar_t c : s + L",") {
        if (c == L',' || c == L';') {
            while (!cur.empty() && iswspace(cur.back())) cur.pop_back();
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
        } else if (!(cur.empty() && iswspace(c))) {
            cur += static_cast<wchar_t>(towlower(c));
        }
    }
    return out;
}

}  // namespace

std::wstring Config::Path() { return dolby::DataDirectory() + L"\\config.ini"; }

void Config::Load() {
    const std::wstring path = Path();
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    const bool missing = GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad) == FALSE;
    // An existing but empty file is what ChooseDataDirectory leaves on the very first run.
    const bool empty = !missing && fad.nFileSizeHigh == 0 && fad.nFileSizeLow == 0;
    if (missing || empty) {
        // First run: write a commented template (UTF-16 so accents survive).
        HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                               missing ? CREATE_NEW : CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f != INVALID_HANDLE_VALUE) {
            DWORD w;
            WORD bom = 0xFEFF;
            WriteFile(f, &bom, sizeof(bom), &w, nullptr);
            WriteFile(f, kTemplate, static_cast<DWORD>(wcslen(kTemplate) * sizeof(wchar_t)), &w, nullptr);
            CloseHandle(f);
        }
    }
    autoMode = GetInt(L"General", L"AutoMode", 1) != 0;
    notifications = GetInt(L"General", L"Notifications", 1) != 0;
    pollMs = std::max(500, GetInt(L"General", L"PollMs", 2000));
    stableMs = std::max(0, GetInt(L"General", L"StableMs", 4000));
    std::wstring lang = Get(L"General", L"Language", L"auto");
    g_language = _wcsicmp(lang.c_str(), L"en") == 0   ? Language::English
                 : _wcsicmp(lang.c_str(), L"fr") == 0 ? Language::French
                                                      : Language::Auto;
    games = List(L"Games");
    notGames = List(L"NotGames");
    lastProfile = GetInt(L"State", L"LastProfile", 0);
    previousProfile = GetInt(L"State", L"PreviousProfile", 0);
    activeProfile = GetInt(L"State", L"ActiveProfile", 0);
    activeWasAuto = GetInt(L"State", L"ActiveWasAuto", 0) != 0;
    g_hasSaved = true;
    g_autoMode = autoMode;
    g_notifications = notifications;
    g_lastProfile = lastProfile;
    g_previousProfile = previousProfile;
    g_activeProfile = activeProfile;
    g_activeWasAuto = activeWasAuto ? 1 : 0;
}

void Config::Save() const {
    // Write only what differs from what is already on disk: each WritePrivateProfileString
    // rewrites config.ini, and most saves (e.g. after a switch) change a single key.
    if (!g_hasSaved || autoMode != g_autoMode)
        Put(L"General", L"AutoMode", autoMode ? L"1" : L"0");
    if (!g_hasSaved || notifications != g_notifications)
        Put(L"General", L"Notifications", notifications ? L"1" : L"0");
    if (!g_hasSaved || lastProfile != g_lastProfile)
        Put(L"State", L"LastProfile", std::to_wstring(lastProfile));
    if (!g_hasSaved || previousProfile != g_previousProfile)
        Put(L"State", L"PreviousProfile", std::to_wstring(previousProfile));
    if (!g_hasSaved || activeProfile != g_activeProfile)
        Put(L"State", L"ActiveProfile", std::to_wstring(activeProfile));
    if (!g_hasSaved || (activeWasAuto ? 1 : 0) != g_activeWasAuto)
        Put(L"State", L"ActiveWasAuto", activeWasAuto ? L"1" : L"0");
    g_hasSaved = true;
    g_autoMode = autoMode;
    g_notifications = notifications;
    g_lastProfile = lastProfile;
    g_previousProfile = previousProfile;
    g_activeProfile = activeProfile;
    g_activeWasAuto = activeWasAuto ? 1 : 0;
}
