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
    L"NotGames=\r\n";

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
    if (GetFileAttributesW(Path().c_str()) == INVALID_FILE_ATTRIBUTES) {
        // First run: write a commented template (UTF-16 so accents survive).
        HANDLE f = CreateFileW(Path().c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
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
}

void Config::Save() const {
    Put(L"General", L"AutoMode", autoMode ? L"1" : L"0");
    Put(L"General", L"Notifications", notifications ? L"1" : L"0");
}
