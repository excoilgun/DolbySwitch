#include "dolby_app.h"

#include <shellapi.h>
#include <shlobj.h>
#include <uiautomation.h>
#include <winrt/base.h>

#include <vector>

namespace dolby_app {
namespace {

constexpr wchar_t kWindowTitle[] = L"Dolby Access";
constexpr wchar_t kSettingsUri[] = L"dl-dolbyaccess://Navigate/SoundSettings";
// Registry value type Windows uses for a WinRT string in ApplicationData settings.
constexpr DWORD kWinRtStringType = 0x5F5E10C;

[[noreturn]] void Fail(const wchar_t* msg) { throw winrt::hresult_error(E_FAIL, msg); }

// %LOCALAPPDATA%\Packages\DolbyLaboratories.DolbyAccess_<publisher id>
std::wstring PackageDirectory() {
    PWSTR local = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) return {};
    std::wstring base = std::wstring(local) + L"\\Packages\\";
    CoTaskMemFree(local);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((base + L"DolbyLaboratories.DolbyAccess_*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return {};
    FindClose(h);
    return base + fd.cFileName;
}

// ---- settings.dat (the app's private registry hive) --------------------------
// RegLoadAppKey loads an app hive without admin rights, even while Dolby Access has it open.

struct Hive {
    HKEY root = nullptr;
    explicit Hive(REGSAM access) {
        std::wstring file = PackageDirectory() + L"\\Settings\\settings.dat";
        if (RegLoadAppKeyW(file.c_str(), &root, access, 0, 0) != ERROR_SUCCESS) root = nullptr;
    }
    ~Hive() { if (root) RegCloseKey(root); }
};

bool ReadWinRtString(const wchar_t* subKey, const wchar_t* name, std::wstring& out) {
    Hive hive(KEY_READ);
    if (!hive.root) return false;
    DWORD type = 0, size = 0;
    if (RegGetValueW(hive.root, subKey, name, RRF_RT_ANY, &type, nullptr, &size) != ERROR_SUCCESS) return false;
    std::vector<BYTE> data(size);
    if (RegGetValueW(hive.root, subKey, name, RRF_RT_ANY, &type, data.data(), &size) != ERROR_SUCCESS) return false;
    if (type != kWinRtStringType || size < 10) return false;
    // Layout: UTF-16 string, NUL, then an 8-byte FILETIME timestamp.
    out.assign(reinterpret_cast<const wchar_t*>(data.data()), (size - 8) / sizeof(wchar_t));
    while (!out.empty() && out.back() == L'\0') out.pop_back();
    return true;
}

bool WriteWinRtString(const wchar_t* subKey, const wchar_t* name, const std::wstring& value) {
    Hive hive(KEY_ALL_ACCESS);
    if (!hive.root) return false;
    HKEY key = nullptr;
    if (RegOpenKeyExW(hive.root, subKey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) return false;
    size_t chars = value.size() + 1;
    std::vector<BYTE> data(chars * sizeof(wchar_t) + sizeof(FILETIME));
    memcpy(data.data(), value.c_str(), chars * sizeof(wchar_t));
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    memcpy(data.data() + chars * sizeof(wchar_t), &now, sizeof(now));
    LSTATUS rc = RegSetValueExW(key, name, 0, kWinRtStringType, data.data(), static_cast<DWORD>(data.size()));
    RegCloseKey(key);
    return rc == ERROR_SUCCESS;
}

// Returns the JSON object stored under "key" at the top level of `json`, or empty.
std::wstring ExtractObject(const std::wstring& json, const std::wstring& key) {
    size_t pos = json.find(L"\"" + key + L"\":{");
    if (pos == std::wstring::npos) return {};
    size_t start = json.find(L'{', pos);
    int depth = 0;
    bool inString = false;
    for (size_t i = start; i < json.size(); ++i) {
        wchar_t c = json[i];
        if (inString) {
            if (c == L'\\') ++i;
            else if (c == L'"') inString = false;
        } else if (c == L'"') {
            inString = true;
        } else if (c == L'{') {
            ++depth;
        } else if (c == L'}' && --depth == 0) {
            return json.substr(start, i - start + 1);
        }
    }
    return {};
}

// ---- UI Automation -------------------------------------------------------------

winrt::com_ptr<IUIAutomation> Uia() {
    return winrt::create_instance<IUIAutomation>(__uuidof(CUIAutomation));
}

winrt::com_ptr<IUIAutomationElement> FindWindowElement(IUIAutomation* uia) {
    winrt::com_ptr<IUIAutomationElement> root, window;
    winrt::com_ptr<IUIAutomationCondition> cond;
    if (FAILED(uia->GetRootElement(root.put()))) return nullptr;
    VARIANT name;
    name.vt = VT_BSTR;
    name.bstrVal = SysAllocString(kWindowTitle);
    HRESULT hr = uia->CreatePropertyCondition(UIA_NamePropertyId, name, cond.put());
    VariantClear(&name);
    if (FAILED(hr)) return nullptr;
    root->FindFirst(TreeScope_Children, cond.get(), window.put());
    return window;
}

winrt::com_ptr<IUIAutomationElement> FindProfileItem(IUIAutomation* uia, IUIAutomationElement* window, Profile p) {
    const ProfileInfo* info = InfoOf(p);
    if (!window || !info) return nullptr;
    winrt::com_ptr<IUIAutomationCondition> cond;
    VARIANT type;
    type.vt = VT_I4;
    type.lVal = UIA_ListItemControlTypeId;
    if (FAILED(uia->CreatePropertyCondition(UIA_ControlTypePropertyId, type, cond.put()))) return nullptr;
    winrt::com_ptr<IUIAutomationElementArray> items;
    if (FAILED(window->FindAll(TreeScope_Descendants, cond.get(), items.put())) || !items) return nullptr;

    // AutomationId is "SoundProfileNavigation_<key>", with "_enabled" appended on the active one.
    std::wstring id = std::wstring(L"SoundProfileNavigation_") + info->uiaKey;
    int count = 0;
    items->get_Length(&count);
    for (int i = 0; i < count; ++i) {
        winrt::com_ptr<IUIAutomationElement> item;
        if (FAILED(items->GetElement(i, item.put()))) continue;
        BSTR aid = nullptr;
        if (SUCCEEDED(item->get_CurrentAutomationId(&aid)) && aid) {
            std::wstring s(aid);
            SysFreeString(aid);
            if (s == id || s == id + L"_enabled") return item;
        }
    }
    return nullptr;
}

bool SelectItem(IUIAutomationElement* item) {
    winrt::com_ptr<IUIAutomationSelectionItemPattern> pattern;
    if (FAILED(item->GetCurrentPatternAs(UIA_SelectionItemPatternId, IID_PPV_ARGS(pattern.put()))) || !pattern) return false;
    return SUCCEEDED(pattern->Select());
}

void CloseWindowElement(IUIAutomationElement* window) {
    winrt::com_ptr<IUIAutomationWindowPattern> pattern;
    if (SUCCEEDED(window->GetCurrentPatternAs(UIA_WindowPatternId, IID_PPV_ARGS(pattern.put()))) && pattern)
        pattern->Close();
}

bool SelectAndWait(IUIAutomation* uia, Profile p, DWORD settleMs) {
    auto window = FindWindowElement(uia);
    auto item = FindProfileItem(uia, window.get(), p);
    if (!item || !SelectItem(item.get())) return false;
    Sleep(settleMs);
    return true;
}

}  // namespace

bool IsInstalled() { return !PackageDirectory().empty(); }

void Open() { ShellExecuteW(nullptr, L"open", kSettingsUri, nullptr, nullptr, SW_SHOWNORMAL); }

bool SetRememberedProfile(Profile p) {
    const ProfileInfo* info = InfoOf(p);
    if (!info) return false;
    // DapProfile is the active profile's entry of _profileParameters (EQ settings + "Type").
    std::wstring params, entry;
    if (ReadWinRtString(L"LocalState\\UserSettingsService", L"_profileParameters", params))
        entry = ExtractObject(params, info->dolbyType);
    if (entry.empty()) entry = std::wstring(L"{\"Type\":\"") + info->dolbyType + L"\"}";
    return WriteWinRtString(L"LocalState\\Common", L"DapProfile", entry);
}

bool IsWindowOpen() {
    try {
        auto uia = Uia();
        return FindWindowElement(uia.get()) != nullptr;
    } catch (...) {
        return false;
    }
}

bool SelectInOpenWindow(Profile p) {
    try {
        auto uia = Uia();
        auto window = FindWindowElement(uia.get());
        if (!window) return false;
        auto item = FindProfileItem(uia.get(), window.get(), p);
        return item && SelectItem(item.get());
    } catch (...) {
        return false;
    }
}

int Calibrate(dolby::Calibration& out) {
    auto endpoints = dolby::DolbyEndpoints();
    if (endpoints.empty()) Fail(L"no audio output with Dolby Atmos enabled");
    Profile before = dolby::ActiveProfile(endpoints.front());

    auto uia = Uia();
    bool wasOpen = FindWindowElement(uia.get()) != nullptr;
    Open();

    // Wait for the profile list to show up.
    winrt::com_ptr<IUIAutomationElement> window;
    for (int i = 0; i < 100; ++i) {
        window = FindWindowElement(uia.get());
        if (window && FindProfileItem(uia.get(), window.get(), Profile::Game)) break;
        window = nullptr;
        Sleep(250);
    }
    if (!window) Fail(L"Dolby Access did not show its profile list");

    dolby::Calibration result;
    for (const ProfileInfo& info : kProfiles) {
        if (!SelectAndWait(uia.get(), info.id, 2500)) Fail(L"could not select a profile in Dolby Access");
        dolby::Snapshot snap;
        for (const auto& ep : endpoints) snap[ep] = dolby::Read(ep);
        result.Set(info.id, std::move(snap));
    }

    if (InfoOf(before)) SelectAndWait(uia.get(), before, 1500);
    if (!wasOpen) {
        if (auto w = FindWindowElement(uia.get())) CloseWindowElement(w.get());
    }
    if (!result.Save()) Fail(L"could not save the calibration file");
    out = std::move(result);
    return static_cast<int>(endpoints.size());
}

}  // namespace dolby_app
