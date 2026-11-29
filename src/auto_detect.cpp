#include "auto_detect.h"

#include <shellapi.h>

#include <cwctype>
#include <set>
#include <vector>

namespace {

std::wstring Lower(std::wstring s) {
    for (auto& c : s) c = static_cast<wchar_t>(towlower(c));
    return s;
}

bool Contains(const std::wstring& haystack, const wchar_t* needle) { return haystack.find(needle) != std::wstring::npos; }

std::wstring FileName(const std::wstring& path) {
    size_t p = path.find_last_of(L"\\/");
    return p == std::wstring::npos ? path : path.substr(p + 1);
}

// Apps that can be fullscreen or live near games but are never games (lowercase .exe names):
// launchers, shell, browsers, media players, call apps and common tools.
const std::set<std::wstring> kNotGames = {
    // launchers & shell
    L"explorer.exe", L"steam.exe", L"steamwebhelper.exe", L"epicgameslauncher.exe", L"battle.net.exe",
    L"riotclientservices.exe", L"riotclientux.exe", L"eadesktop.exe", L"galaxyclient.exe",
    L"ubisoftconnect.exe", L"upc.exe", L"xboxpcapp.exe", L"gamebar.exe", L"applicationframehost.exe",
    L"searchhost.exe", L"startmenuexperiencehost.exe", L"shellexperiencehost.exe", L"lockapp.exe",
    L"dolbyaccess.exe", L"dolbyswitch.exe", L"taskmgr.exe",
    // browsers
    L"chrome.exe", L"msedge.exe", L"firefox.exe", L"brave.exe", L"opera.exe", L"vivaldi.exe",
    L"comet.exe", L"librewolf.exe", L"arc.exe", L"zen.exe", L"floorp.exe", L"waterfox.exe",
    L"thorium.exe", L"chromium.exe",
    // video & music players
    L"vlc.exe", L"mpc-hc.exe", L"mpc-hc64.exe", L"mpc-be64.exe", L"mpv.exe", L"potplayermini64.exe",
    L"potplayer64.exe", L"kodi.exe", L"plex.exe", L"stremio.exe", L"video.ui.exe",
    L"microsoft.media.player.exe", L"wmplayer.exe", L"spotify.exe", L"tidal.exe", L"deezer.exe",
    L"itunes.exe", L"applemusic.exe", L"foobar2000.exe", L"musicbee.exe", L"aimp.exe",
    // call apps & tools
    L"discord.exe", L"teams.exe", L"ms-teams.exe", L"zoom.exe", L"slack.exe", L"whatsapp.exe",
    L"mstsc.exe", L"powerpnt.exe", L"code.exe", L"windowsterminal.exe", L"obs64.exe"};

const wchar_t* const kGameFolders[] = {
    L"\\steamapps\\common\\", L"\\epic games\\", L"\\riot games\\", L"\\xboxgames\\",
    L"\\gog galaxy\\games\\", L"\\gog games\\", L"\\ubisoft game launcher\\games\\", L"\\ea games\\",
    L"\\battle.net\\games\\", L"\\rockstar games\\", L"\\amazon games\\library\\"};

std::wstring ProcessPath(DWORD pid) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return {};
    wchar_t buf[MAX_PATH * 2];
    DWORD size = _countof(buf);
    std::wstring path;
    if (QueryFullProcessImageNameW(h, 0, buf, &size)) path.assign(buf, size);
    CloseHandle(h);
    return Lower(path);
}

bool IsAlive(DWORD pid) {
    HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, pid);
    if (!h) return false;
    bool alive = WaitForSingleObject(h, 0) == WAIT_TIMEOUT;
    CloseHandle(h);
    return alive;
}

bool IsFullscreen(HWND hwnd) {
    if (!hwnd) return false;
    wchar_t cls[64] = {};
    GetClassNameW(hwnd, cls, _countof(cls));
    if (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW") || !wcscmp(cls, L"Shell_TrayWnd")) return false;
    RECT r;
    MONITORINFO mi{sizeof(mi)};
    if (!GetWindowRect(hwnd, &r) || !GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi)) return false;
    return r.left <= mi.rcMonitor.left && r.top <= mi.rcMonitor.top && r.right >= mi.rcMonitor.right &&
           r.bottom >= mi.rcMonitor.bottom;
}

struct WindowInfo {
    HWND hwnd = nullptr;
    DWORD pid = 0;
    std::wstring path, exe;
};

WindowInfo Foreground() {
    WindowInfo w;
    w.hwnd = GetForegroundWindow();
    if (!w.hwnd) return w;
    GetWindowThreadProcessId(w.hwnd, &w.pid);
    w.path = ProcessPath(w.pid);
    w.exe = FileName(w.path);
    if (w.exe == L"applicationframehost.exe") {
        // Store apps: the real process owns a child window of the frame.
        struct Ctx { DWORD frame; DWORD found; } ctx{w.pid, 0};
        EnumChildWindows(w.hwnd, [](HWND child, LPARAM lp) -> BOOL {
            auto* c = reinterpret_cast<Ctx*>(lp);
            DWORD pid = 0;
            GetWindowThreadProcessId(child, &pid);
            if (pid != c->frame) { c->found = pid; return FALSE; }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&ctx));
        if (ctx.found) {
            w.pid = ctx.found;
            w.path = ProcessPath(w.pid);
            w.exe = FileName(w.path);
        }
    }
    return w;
}

}  // namespace

struct AutoDetector::Impl {
    std::set<std::wstring> games, notGames;
    std::set<std::wstring> knownGamePaths;  // Xbox Game Bar's detected games
    ULONGLONG knownGamesAt = 0;
    DWORD lastGamePid = 0;
    std::wstring lastGameExe;
    ULONGLONG lastGameSeenAt = 0;

    explicit Impl(const Config& cfg) : games(cfg.games.begin(), cfg.games.end()), notGames(kNotGames) {
        notGames.insert(cfg.notGames.begin(), cfg.notGames.end());
        for (const auto& g : cfg.games) notGames.erase(g);
    }

    void RefreshKnownGames() {
        if (knownGamesAt && GetTickCount64() - knownGamesAt < 60'000) return;
        knownGamesAt = GetTickCount64();
        knownGamePaths.clear();
        HKEY root;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"System\\GameConfigStore\\Children", 0, KEY_READ, &root) != ERROR_SUCCESS) return;
        wchar_t name[256];
        for (DWORD i = 0;; ++i) {
            DWORD len = _countof(name);
            if (RegEnumKeyExW(root, i, name, &len, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
            wchar_t path[MAX_PATH * 2];
            DWORD size = sizeof(path);
            if (RegGetValueW(root, name, L"MatchedExeFullPath", RRF_RT_REG_SZ, nullptr, path, &size) == ERROR_SUCCESS)
                knownGamePaths.insert(Lower(path));
        }
        RegCloseKey(root);
    }

    bool IsGame(const WindowInfo& w) {
        if (w.exe.empty() || notGames.count(w.exe)) return false;
        if (games.count(w.exe)) return true;
        RefreshKnownGames();
        if (knownGamePaths.count(w.path)) return true;
        for (const wchar_t* folder : kGameFolders)
            if (Contains(w.path, folder)) return true;
        QUERY_USER_NOTIFICATION_STATE state;
        if (SUCCEEDED(SHQueryUserNotificationState(&state)) && state == QUNS_RUNNING_D3D_FULL_SCREEN) return true;
        // A fullscreen app that is not a browser, player or known tool is very likely a game.
        return IsFullscreen(w.hwnd) && !Contains(w.path, L"\\windows\\");
    }

    Detection Detect() {
        WindowInfo fg = Foreground();
        if (IsGame(fg)) {
            lastGamePid = fg.pid;
            lastGameExe = fg.exe;
            lastGameSeenAt = GetTickCount64();
            return {Profile::Game, fg.exe};
        }
        // A game left less than a minute ago (alt-tab, overlay...) and still running keeps Game.
        if (lastGamePid && GetTickCount64() - lastGameSeenAt < 60'000 && IsAlive(lastGamePid))
            return {Profile::Game, lastGameExe};
        lastGamePid = 0;
        return {Profile::Music, L""};
    }
};

AutoDetector::AutoDetector(const Config& config) : impl_(new Impl(config)) {}
AutoDetector::~AutoDetector() { delete impl_; }

Detection AutoDetector::Detect() {
    try {
        return impl_->Detect();
    } catch (...) {
        return {};
    }
}

std::wstring AutoDetector::Explain() {
    WindowInfo fg = Foreground();
    return L"foreground=" + (fg.exe.empty() ? std::wstring(L"?") : fg.exe) + (impl_->IsGame(fg) ? L" (game)" : L"") +
           (IsFullscreen(fg.hwnd) ? L" (fullscreen)" : L"");
}
