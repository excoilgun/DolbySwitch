// DolbySwitch - switch Dolby Access sound profiles from the notification area,
// or automatically: Game while you play, Music the rest of the time.

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <winrt/base.h>

#include <fcntl.h>
#include <io.h>

#include <algorithm>
#include <atomic>
#include <cwctype>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "auto_detect.h"
#include "config.h"
#include "dolby_app.h"
#include "dolby_store.h"
#include "history.h"
#include "profiles.h"
#include "strings.h"
#include "tray_icon.h"

namespace {

constexpr UINT WM_TRAY = WM_APP + 1;
constexpr UINT WM_APPLIED = WM_APP + 2;     // lParam: ApplyResult*
constexpr UINT WM_DETECTED = WM_APP + 3;    // lParam: DetectMsg*
constexpr UINT WM_CALIBRATED = WM_APP + 4;  // lParam: CalibrationResult*
constexpr UINT WM_SHOWMENU = WM_APP + 5;    // sent by a second instance

enum MenuId : UINT {
    ID_AUTO = 100,
    ID_DETECTED,
    ID_PROFILE_FIRST = 201,  // 201..207
    ID_OPEN = 300,
    ID_CALIBRATE,
    ID_STARTUP,
    ID_NOTIFY,
    ID_QUIT,
};
// 全局热键已移除（仅保留托盘菜单）：不再调用 RegisterHotKey，避免与其它程序冲突或误触。
constexpr wchar_t kWindowClass[] = L"DolbySwitch.Tray";
constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

struct ApplyResult {
    Profile profile;
    bool automatic;
    bool uncalibratedOutput;
    std::wstring reason, error;
};
struct DetectMsg {
    Detection stable;    // situation that lasted long enough to act on
    Detection current;   // what is happening right now
    Profile active;      // profile currently applied (Dolby store)
};
struct CalibrationResult {
    int outputs;
    std::wstring error;
};

std::wstring Format(const wchar_t* fmt, const std::wstring& a, const std::wstring& b = L"") {
    wchar_t buf[1024];
    _snwprintf_s(buf, _countof(buf), _TRUNCATE, fmt, a.c_str(), b.c_str());  // truncate, never abort
    return buf;
}

Profile FromIni(int v) {
    const Profile p = static_cast<Profile>(v);
    return History::Valid(p) ? p : Profile::None;
}

// ---- Background worker: everything slow or COM-heavy runs here, in order ----------

class Worker {
public:
    Worker() : thread_([this] { Run(); }) {}
    ~Worker() {
        { std::lock_guard l(m_); stop_ = true; }
        cv_.notify_all();
        thread_.join();
    }
    void Post(std::function<void()> task) {
        { std::lock_guard l(m_); tasks_.push_back(std::move(task)); }
        cv_.notify_one();
    }

private:
    void Run() {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        for (;;) {
            std::function<void()> task;
            {
                std::unique_lock l(m_);
                cv_.wait(l, [this] { return stop_ || !tasks_.empty(); });
                if (stop_) break;
                task = std::move(tasks_.front());
                tasks_.pop_front();
            }
            task();
        }
        winrt::uninit_apartment();
    }
    std::mutex m_;
    std::condition_variable cv_;
    std::deque<std::function<void()>> tasks_;
    bool stop_ = false;
    std::thread thread_;
};

// ---- Application ------------------------------------------------------------------

class App {
public:
    bool Init(HINSTANCE inst);
    int Run();

private:
    static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
    LRESULT Handle(UINT msg, WPARAM wp, LPARAM lp);

    void AddTrayIcon();
    void UpdateTrayIcon();
    void Notify(const std::wstring& text, bool clickToRecalibrate = false);
    void ShowMenu();
    void OnCommand(UINT id);
    void ToggleLastTwo();
    void SaveHistory();

    void RequestProfile(Profile p, bool automatic, const std::wstring& reason = L"");
    void StartCalibration();
    void SetAutoMode(bool on);
    void DetectionLoop();

    static bool StartsWithWindows();
    static void SetStartWithWindows(bool on);

    HINSTANCE inst_ = nullptr;
    HWND hwnd_ = nullptr;
    UINT taskbarCreated_ = 0;
    HICON icon_ = nullptr;
    Config config_;

    History history_;                      // last two hand-picked profiles, also saved in config.ini
    Profile autoPending_ = Profile::None;  // profile Auto mode asked for and we have not seen yet
    Profile lastAutoTarget_ = Profile::None;
    Detection detected_;
    bool balloonRecalibrates_ = false;
    bool warnedUncalibrated_ = false;

    std::atomic<bool> calibrating_{false};
    std::atomic<bool> autoMode_{true};
    std::atomic<bool> quitting_{false};
    HANDLE wake_ = nullptr;  // wakes the detection loop

    std::unique_ptr<Worker> worker_;
    std::shared_ptr<dolby::Calibration> calibration_ = std::make_shared<dolby::Calibration>();  // worker thread only
    std::thread detection_;
};

bool App::Init(HINSTANCE inst) {
    inst_ = inst;
    config_.Load();
    autoMode_ = config_.autoMode;
    wake_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.lpszClassName = kWindowClass;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    RegisterClassExW(&wc);
    hwnd_ = CreateWindowExW(WS_EX_TOOLWINDOW, kWindowClass, L"DolbySwitch", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, this);
    if (!hwnd_) return false;
    taskbarCreated_ = RegisterWindowMessageW(L"TaskbarCreated");

    worker_ = std::make_unique<Worker>();
    auto calib = calibration_;
    bool needsCalibration = !calib->Load();
    worker_->Post([this, calib] {
        // Initial state: what Dolby currently applies.
        try {
            auto eps = dolby::DolbyEndpoints();
            Profile p = eps.empty() ? Profile::None : dolby::ActiveProfile(eps.front());
            PostMessageW(hwnd_, WM_APPLIED, 0, reinterpret_cast<LPARAM>(new ApplyResult{p, false, false, L"init", L""}));
        } catch (...) {
        }
    });

    AddTrayIcon();

    if (needsCalibration) {
        if (MessageBoxW(hwnd_, S().firstRunText, S().firstRunTitle, MB_OKCANCEL | MB_ICONINFORMATION | MB_SETFOREGROUND) == IDOK)
            StartCalibration();
    }

    detection_ = std::thread([this] { DetectionLoop(); });
    return true;
}

int App::Run() {
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    quitting_ = true;
    SetEvent(wake_);
    if (detection_.joinable()) detection_.join();
    worker_.reset();
    return 0;
}

// ---- Tray icon --------------------------------------------------------------------

void App::AddTrayIcon() {
    NOTIFYICONDATAW nid{sizeof(nid)};
    nid.hWnd = hwnd_;
    nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
    nid.uCallbackMessage = WM_TRAY;
    if (icon_) DestroyIcon(icon_);
    icon_ = MakeTrayIcon(history_.current, autoMode_, GetDpiForWindow(hwnd_));
    nid.hIcon = icon_;
    wcscpy_s(nid.szTip, S().appName);
    Shell_NotifyIconW(NIM_ADD, &nid);
    nid.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconW(NIM_SETVERSION, &nid);
    UpdateTrayIcon();
}

void App::UpdateTrayIcon() {
    NOTIFYICONDATAW nid{sizeof(nid)};
    nid.hWnd = hwnd_;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_TIP | NIF_SHOWTIP;
    HICON old = icon_;
    icon_ = MakeTrayIcon(history_.current, autoMode_, GetDpiForWindow(hwnd_));
    nid.hIcon = icon_;
    std::wstring tip = std::wstring(S().appName) + L" - " + ProfileName(history_.current);
    if (autoMode_) tip += L" (Auto)";
    if (calibrating_) tip = S().busy;
    wcsncpy_s(nid.szTip, tip.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
    if (old) DestroyIcon(old);
}

void App::Notify(const std::wstring& text, bool clickToRecalibrate) {
    if (!config_.notifications && !clickToRecalibrate) return;
    balloonRecalibrates_ = clickToRecalibrate;
    NOTIFYICONDATAW nid{sizeof(nid)};
    nid.hWnd = hwnd_;
    nid.uID = 1;
    nid.uFlags = NIF_INFO;
    nid.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND | NIIF_RESPECT_QUIET_TIME;
    wcscpy_s(nid.szInfoTitle, S().appName);
    wcsncpy_s(nid.szInfo, text.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void App::ShowMenu() {
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING | (autoMode_ ? MF_CHECKED : 0) | (calibrating_ ? MF_GRAYED : 0), ID_AUTO,
                S().autoMode);
    if (autoMode_) {
        Profile seen = detected_.profile == Profile::None ? Profile::Music : detected_.profile;
        std::wstring line = Format(S().detected, ProfileName(seen), detected_.reason.empty() ? S().noGame : detected_.reason);
        // Plain item (clicking it does nothing): disabled items are unreadable in some menu themes.
        AppendMenuW(menu, MF_STRING, ID_DETECTED, (L"    " + line).c_str());
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    for (int i = 0; i < kProfileCount; ++i) {
        Profile p = kProfiles[i].id;
        AppendMenuW(menu, MF_STRING | (calibrating_ ? MF_GRAYED : 0), ID_PROFILE_FIRST + i, ProfileName(p));
        if (p == history_.current) {
            MENUITEMINFOW mii{sizeof(mii)};
            mii.fMask = MIIM_FTYPE | MIIM_STATE;
            mii.fType = MFT_STRING | MFT_RADIOCHECK;
            mii.fState = MFS_CHECKED | (calibrating_ ? MFS_GRAYED : 0);
            SetMenuItemInfoW(menu, ID_PROFILE_FIRST + i, FALSE, &mii);
        }
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_OPEN, S().openDolby);
    AppendMenuW(menu, MF_STRING | (calibrating_ ? MF_GRAYED : 0), ID_CALIBRATE, S().recalibrate);
    AppendMenuW(menu, MF_STRING | (StartsWithWindows() ? MF_CHECKED : 0), ID_STARTUP, S().startWithWindows);
    AppendMenuW(menu, MF_STRING | (config_.notifications ? MF_CHECKED : 0), ID_NOTIFY, S().notifications);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_QUIT, S().quit);

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd_);
    UINT id = TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, hwnd_, nullptr);
    PostMessageW(hwnd_, WM_NULL, 0, 0);
    DestroyMenu(menu);
    if (id) OnCommand(id);
}

void App::OnCommand(UINT id) {
    if (id >= ID_PROFILE_FIRST && id < ID_PROFILE_FIRST + kProfileCount) {
        if (autoMode_) {
            SetAutoMode(false);
            Notify(S().manualDisablesAuto);
        }
        RequestProfile(kProfiles[id - ID_PROFILE_FIRST].id, false);
        return;
    }
    switch (id) {
        case ID_AUTO:
            SetAutoMode(!autoMode_);
            Notify(autoMode_ ? S().autoOn : S().autoOff);
            break;
        case ID_OPEN: dolby_app::Open(); break;
        case ID_CALIBRATE: StartCalibration(); break;
        case ID_STARTUP: SetStartWithWindows(!StartsWithWindows()); break;
        case ID_NOTIFY:
            config_.notifications = !config_.notifications;
            config_.Save();
            break;
        case ID_QUIT: DestroyWindow(hwnd_); break;
    }
}

// Left click on the tray icon: flip between the last two profiles picked by hand.
// Switches made by Auto mode do not count. Before any history exists it falls back to
// Music <-> Custom 1. Right click still opens the menu.
void App::ToggleLastTwo() {
    if (calibrating_) return;
    const Profile target = history_.Target();
    if (autoMode_) {
        SetAutoMode(false);  // a manual pick wins over Auto mode, same as choosing a profile in the menu
        Notify(S().manualDisablesAuto);
    }
    RequestProfile(target, false);
}

void App::SaveHistory() {
    config_.lastProfile = static_cast<int>(history_.last);
    config_.previousProfile = static_cast<int>(history_.prev);
    config_.activeProfile = static_cast<int>(history_.current);
    config_.activeWasAuto = history_.currentWasAuto ? 1 : 0;
    config_.Save();
}

// ---- Actions ----------------------------------------------------------------------

void App::SetAutoMode(bool on) {
    autoMode_ = on;
    config_.autoMode = on;
    config_.Save();
    lastAutoTarget_ = Profile::None;  // apply the current situation right away
    SetEvent(wake_);
    UpdateTrayIcon();
}

void App::RequestProfile(Profile p, bool automatic, const std::wstring& reason) {
    if (calibrating_) return;
    // A manual request queued behind a pending Auto switch must not hide that switch from the
    // detection loop, or the Auto profile would be taken for a hand-picked one.
    if (automatic) autoPending_ = p;
    auto calib = calibration_;
    HWND hwnd = hwnd_;
    worker_->Post([p, automatic, reason, calib, hwnd] {
        auto* r = new ApplyResult{p, automatic, false, reason, L""};
        try {
            // 1. Switch the audio processing directly (instant, Dolby Access not needed).
            if (const dolby::Snapshot* snap = calib->Get(p)) {
                for (const auto& ep : dolby::DolbyEndpoints()) {
                    auto it = snap->find(ep);
                    if (it != snap->end()) dolby::Write(ep, it->second);
                    else r->uncalibratedOutput = true;
                }
            } else {
                r->uncalibratedOutput = true;
            }
            // 2. Make Dolby Access show the same profile next time it opens...
            dolby_app::SetRememberedProfile(p);
            // 3. ...and right now if it is open (it then also applies the profile itself).
            if (dolby_app::SelectInOpenWindow(p)) r->uncalibratedOutput = false;
        } catch (const winrt::hresult_error& e) {
            r->error = e.message().c_str();
        } catch (...) {
            r->error = L"unknown error";
        }
        PostMessageW(hwnd, WM_APPLIED, 0, reinterpret_cast<LPARAM>(r));
    });
}

void App::StartCalibration() {
    if (calibrating_.exchange(true)) return;
    UpdateTrayIcon();
    Notify(S().calibrating);
    auto calib = calibration_;
    HWND hwnd = hwnd_;
    worker_->Post([calib, hwnd] {
        auto* r = new CalibrationResult{0, L""};
        try {
            r->outputs = dolby_app::Calibrate(*calib);
        } catch (const winrt::hresult_error& e) {
            r->error = e.message().c_str();
        } catch (...) {
            r->error = L"unknown error";
        }
        PostMessageW(hwnd, WM_CALIBRATED, 0, reinterpret_cast<LPARAM>(r));
    });
}

// Runs on its own thread: looks at what is going on and reports it to the UI thread.
void App::DetectionLoop() {
    winrt::init_apartment(winrt::apartment_type::multi_threaded);
    {
        AutoDetector detector(config_);
        Detection candidate, stable;
        ULONGLONG candidateSince = 0;
        std::wstring endpoint;
        ULONGLONG endpointAt = 0;

        while (!quitting_) {
            auto* msg = new DetectMsg{};
            if (!calibrating_) {
                // Keep the icon in sync even if the profile is changed in Dolby Access itself.
                try {
                    if (endpoint.empty() || GetTickCount64() - endpointAt > 30'000) {
                        auto eps = dolby::DolbyEndpoints();
                        endpoint = eps.empty() ? L"" : eps.front();
                        endpointAt = GetTickCount64();
                    }
                    if (!endpoint.empty()) msg->active = dolby::ActiveProfile(endpoint);
                } catch (...) {
                    endpoint.clear();
                }
                if (autoMode_) {
                    Detection d = detector.Detect();
                    ULONGLONG now = GetTickCount64();
                    if (d.profile != candidate.profile) {
                        candidate = d;
                        candidateSince = now;
                    } else {
                        candidate.reason = d.reason;
                    }
                    if (now - candidateSince >= static_cast<ULONGLONG>(config_.stableMs)) stable = candidate;
                    msg->current = d;
                    msg->stable = stable;
                } else {
                    candidate = stable = {};
                }
            }
            PostMessageW(hwnd_, WM_DETECTED, 0, reinterpret_cast<LPARAM>(msg));
            WaitForSingleObject(wake_, autoMode_ ? config_.pollMs : 5000);
        }
    }
    winrt::uninit_apartment();
}

// ---- Window procedure ---------------------------------------------------------------

LRESULT CALLBACK App::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        reinterpret_cast<App*>(cs->lpCreateParams)->hwnd_ = hwnd;
    }
    auto* app = reinterpret_cast<App*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    return app ? app->Handle(msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT App::Handle(UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == taskbarCreated_ && taskbarCreated_) {  // Explorer restarted
        AddTrayIcon();
        return 0;
    }
    switch (msg) {
        case WM_TRAY:
            switch (LOWORD(lp)) {
                case NIN_SELECT:        // left click (NOTIFYICON_VERSION_4)
                case NIN_KEYSELECT:     // Enter/Space on the icon
                case WM_LBUTTONUP:      // older shells
                    ToggleLastTwo();
                    break;
                case WM_RBUTTONUP:
                case WM_CONTEXTMENU:
                    ShowMenu();
                    break;
                case NIN_BALLOONUSERCLICK:
                    if (balloonRecalibrates_) StartCalibration();
                    break;
            }
            return 0;

        case WM_SHOWMENU:
            ShowMenu();
            return 0;

        case WM_APPLIED: {
            std::unique_ptr<ApplyResult> r(reinterpret_cast<ApplyResult*>(lp));
            if (r->automatic) autoPending_ = Profile::None;
            if (!r->error.empty()) {
                Notify(Format(S().errorPrefix, r->error));
                return 0;
            }
            if (r->reason == L"init") {
                // First read of what Dolby currently applies: restore the pair saved at the last run.
                // If no audio output is ready yet, keep the saved pair for the first real reading.
                if (history_.Restore(r->profile, FromIni(config_.lastProfile), FromIni(config_.previousProfile),
                                     FromIni(config_.activeProfile), config_.activeWasAuto != 0))
                    SaveHistory();
                UpdateTrayIcon();
                return 0;
            }
            // Auto mode switches do not count: only hand-picked profiles enter the history.
            if (r->automatic) history_.Auto(r->profile);
            else history_.Manual(r->profile);
            SaveHistory();
            UpdateTrayIcon();
            if (r->uncalibratedOutput && !warnedUncalibrated_) {
                warnedUncalibrated_ = true;
                Notify(S().newOutput, true);
            } else if (r->automatic) {
                Notify(Format(S().autoSwitchedTo, ProfileName(r->profile), r->reason.empty() ? S().noGame : r->reason));
            } else {
                Notify(Format(S().switchedTo, ProfileName(r->profile)));
            }
            return 0;
        }

        case WM_DETECTED: {
            std::unique_ptr<DetectMsg> d(reinterpret_cast<DetectMsg*>(lp));
            detected_ = d->current;
            if (d->active != Profile::None && d->active != history_.current) {
                if (d->active == autoPending_) {
                    autoPending_ = Profile::None;  // our own Auto switch, seen before WM_APPLIED
                    history_.Auto(d->active);
                } else if (history_.current == Profile::None) {
                    // First real reading (no audio output was ready at startup): restore the saved pair.
                    history_.Restore(d->active, FromIni(config_.lastProfile), FromIni(config_.previousProfile),
                                     FromIni(config_.activeProfile), config_.activeWasAuto != 0);
                } else {
                    history_.Manual(d->active);  // changed by hand in Dolby Access
                }
                SaveHistory();
                UpdateTrayIcon();
            }
            Profile target = d->stable.profile;
            if (autoMode_ && !calibrating_ && target != Profile::None && target != lastAutoTarget_) {
                lastAutoTarget_ = target;
                if (target != history_.current) RequestProfile(target, true, d->stable.reason);
            }
            return 0;
        }

        case WM_CALIBRATED: {
            std::unique_ptr<CalibrationResult> r(reinterpret_cast<CalibrationResult*>(lp));
            calibrating_ = false;
            warnedUncalibrated_ = false;
            UpdateTrayIcon();
            if (r->error.empty()) {
                Notify(Format(S().calibrationDone, std::to_wstring(r->outputs)).c_str());
            } else {
                Notify(Format(S().calibrationFailed, r->error), true);
            }
            lastAutoTarget_ = Profile::None;
            SetEvent(wake_);
            return 0;
        }

        case WM_DPICHANGED:
        case WM_SETTINGCHANGE:
            UpdateTrayIcon();
            break;

        case WM_DESTROY: {
            NOTIFYICONDATAW nid{sizeof(nid)};
            nid.hWnd = hwnd_;
            nid.uID = 1;
            Shell_NotifyIconW(NIM_DELETE, &nid);
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}

// ---- Start with Windows ----------------------------------------------------------------

bool App::StartsWithWindows() {
    return RegGetValueW(HKEY_CURRENT_USER, kRunKey, L"DolbySwitch", RRF_RT_REG_SZ, nullptr, nullptr, nullptr) == ERROR_SUCCESS;
}

void App::SetStartWithWindows(bool on) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) return;
    if (on) {
        wchar_t exe[MAX_PATH];
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring cmd = L"\"" + std::wstring(exe) + L"\"";
        RegSetValueExW(key, L"DolbySwitch", 0, REG_SZ, reinterpret_cast<const BYTE*>(cmd.c_str()),
                       static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(key, L"DolbySwitch");
    }
    RegCloseKey(key);
}

bool WindowsIsSupported() {
    // IAudioSystemEffectsPropertyStore arrived with Windows 11 22H2 (build 22621).
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    auto fn = reinterpret_cast<RtlGetVersionFn>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
    OSVERSIONINFOW v{sizeof(v)};
    return fn && fn(&v) == 0 && v.dwBuildNumber >= 22621;
}

}  // namespace

// `DolbySwitch.exe --detect [seconds]`: prints what Auto mode sees, once per second, in the
// console it was started from. Handy to tune config.ini or to attach to a bug report.
int DetectToConsole(const wchar_t* args) {
    DWORD type = GetFileType(GetStdHandle(STD_OUTPUT_HANDLE));
    if (type != FILE_TYPE_DISK && type != FILE_TYPE_PIPE) {  // not redirected: use a console
        if (!AttachConsole(ATTACH_PARENT_PROCESS)) AllocConsole();
        FILE* out = nullptr;
        _wfreopen_s(&out, L"CONOUT$", L"w", stdout);
    }
    _setmode(_fileno(stdout), _O_U8TEXT);
    int seconds = 10;
    if (const wchar_t* n = wcsstr(args, L"--detect")) {
        n += 8;
        while (*n == L' ' || *n == L'\t') ++n;
        if (iswdigit(*n)) seconds = std::max(1, _wtoi(n));  // keep the 10 s default when no number is given
    }
    winrt::init_apartment(winrt::apartment_type::multi_threaded);
    Config config;
    config.Load();
    AutoDetector detector(config);
    wprintf(L"\n");
    for (int i = 0; i < seconds; ++i) {
        Detection d = detector.Detect();
        wprintf(L"[%2d] %-12s %-24s %s\n", i + 1, d.profile == Profile::None ? L"-" : ProfileName(d.profile),
                d.reason.c_str(), detector.Explain().c_str());
        fflush(stdout);
        Sleep(1000);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR args, int) {
    if (args && wcsstr(args, L"--detect")) return DetectToConsole(args);

    HANDLE single = CreateMutexW(nullptr, TRUE, L"Local\\DolbySwitch.SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND other = FindWindowW(kWindowClass, nullptr)) PostMessageW(other, WM_SHOWMENU, 0, 0);
        return 0;
    }
    if (!WindowsIsSupported()) {
        MessageBoxW(nullptr, S().unsupportedOs, S().appName, MB_ICONERROR);
        return 1;
    }
    if (!dolby_app::IsInstalled()) {
        MessageBoxW(nullptr, S().dolbyMissing, S().appName, MB_ICONERROR);
        return 1;
    }

    winrt::init_apartment(winrt::apartment_type::single_threaded);
    Gdiplus::GdiplusStartupInput gdiInput;
    ULONG_PTR gdiToken = 0;
    Gdiplus::GdiplusStartup(&gdiToken, &gdiInput, nullptr);

    int rc = 1;
    {
        App app;
        if (app.Init(inst)) rc = app.Run();
    }

    Gdiplus::GdiplusShutdown(gdiToken);
    CloseHandle(single);
    return rc;
}
