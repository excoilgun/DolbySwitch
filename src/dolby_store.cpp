#include "dolby_store.h"

#include <mmdeviceapi.h>
#include <propsys.h>
#include <propvarutil.h>
#include <shlobj.h>
#include <winrt/base.h>

#include <cstdio>
#include <cwchar>
#include <stdexcept>

namespace dolby {
namespace {

constexpr GUID kDolbyApoClsid = {0x45da5c30, 0x2837, 0x4ac4, {0xb1, 0xe2, 0x50, 0xac, 0xc3, 0x86, 0x59, 0x74}};
constexpr wchar_t kRenderInterface[] = L"{e6327cad-dcec-4949-ae8a-991e976a79d2}";

// The three values Dolby Access rewrites on every profile change.
const wchar_t* const kKeys[] = {
    L"{1b4dab55-b1fb-4d8c-8317-f2d4a96efbb8},2",  // runtime parameters
    L"{1b4dab55-b1fb-4d8c-8317-f2d4a96efbb8},5",  // init parameters
    L"{e36464a1-2f4b-440b-a776-8b32b26a7f01},1",  // profile number (01 NN 00 00 00)
};
constexpr const wchar_t* kProfileKey = L"{e36464a1-2f4b-440b-a776-8b32b26a7f01},1";

PROPERTYKEY ParseKey(const std::wstring& s) {
    PROPERTYKEY k{};
    auto comma = s.find(L',');
    winrt::check_hresult(CLSIDFromString(s.substr(0, comma).c_str(), &k.fmtid));
    k.pid = static_cast<DWORD>(_wtoi(s.c_str() + comma + 1));
    return k;
}

struct ActivationHandler : winrt::implements<ActivationHandler, IActivateAudioInterfaceCompletionHandler> {
    winrt::handle done{CreateEventW(nullptr, TRUE, FALSE, nullptr)};
    HRESULT hr = E_PENDING;
    winrt::com_ptr<IUnknown> result;

    STDMETHODIMP ActivateCompleted(IActivateAudioInterfaceAsyncOperation* op) noexcept override {
        HRESULT activateHr = E_FAIL;
        hr = op->GetActivateResult(&activateHr, result.put());
        if (SUCCEEDED(hr)) hr = activateHr;
        SetEvent(done.get());
        return S_OK;
    }
};

winrt::com_ptr<IPropertyStore> OpenUserStore(const std::wstring& endpointId, bool write) {
    std::wstring path = L"\\\\?\\SWD#MMDEVAPI#" + endpointId + L"#" + kRenderInterface;

    // Activation parameter: the CLSID of the Dolby APO whose store we want.
    PROPVARIANT clsid;
    winrt::check_hresult(InitPropVariantFromCLSID(kDolbyApoClsid, &clsid));

    auto handler = winrt::make_self<ActivationHandler>();
    winrt::com_ptr<IActivateAudioInterfaceAsyncOperation> op;
    HRESULT hr = ActivateAudioInterfaceAsync(path.c_str(), __uuidof(IAudioSystemEffectsPropertyStore), &clsid,
                                             handler.get(), op.put());
    PropVariantClear(&clsid);
    winrt::check_hresult(hr);
    if (WaitForSingleObject(handler->done.get(), 5000) != WAIT_OBJECT_0) winrt::throw_hresult(HRESULT_FROM_WIN32(WAIT_TIMEOUT));
    winrt::check_hresult(handler->hr);

    auto fx = handler->result.as<IAudioSystemEffectsPropertyStore>();
    winrt::com_ptr<IPropertyStore> store;
    winrt::check_hresult(fx->OpenUserPropertyStore(write ? STGM_READWRITE : STGM_READ, store.put()));
    return store;
}

std::wstring ToHex(const std::vector<BYTE>& b) {
    static const wchar_t* d = L"0123456789abcdef";
    std::wstring s;
    s.reserve(b.size() * 2);
    for (BYTE x : b) { s += d[x >> 4]; s += d[x & 15]; }
    return s;
}

std::vector<BYTE> FromHex(const std::wstring& s) {
    auto nib = [](wchar_t c) -> int { return c <= L'9' ? c - L'0' : (c | 0x20) - L'a' + 10; };
    std::vector<BYTE> b(s.size() / 2);
    for (size_t i = 0; i < b.size(); ++i) b[i] = static_cast<BYTE>(nib(s[2 * i]) << 4 | nib(s[2 * i + 1]));
    return b;
}

std::wstring LocalAppDataDirectory() {
    PWSTR local = nullptr;
    std::wstring dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) {
        dir = std::wstring(local) + L"\\DolbySwitch";
        CoTaskMemFree(local);
    }
    return dir;
}

bool CopyIfMissing(const std::wstring& src, const std::wstring& dst) {
    if (GetFileAttributesW(dst.c_str()) != INVALID_FILE_ATTRIBUTES) return true;
    if (GetFileAttributesW(src.c_str()) == INVALID_FILE_ATTRIBUTES) return true;
    return CopyFileW(src.c_str(), dst.c_str(), TRUE) != FALSE;
}

std::wstring ChooseDataDirectory() {
    const std::wstring legacy = LocalAppDataDirectory();

    // Portable: keep config.ini and calibration.txt next to the exe. An existing config.ini is
    // taken as proof that the folder is meant to be used as is - nothing is probed or written.
    // Only when config.ini is missing do we create it (or copy the old one); if that fails the
    // folder is not writable (e.g. Program Files) and we fall back to %LOCALAPPDATA%.
    wchar_t exe[32768];
    const DWORD n = GetModuleFileNameW(nullptr, exe, _countof(exe));
    if (n > 0 && n < _countof(exe)) {
        std::wstring dir(exe, n);
        const size_t slash = dir.find_last_of(L"\\/");
        if (slash != std::wstring::npos) {
            dir.resize(slash);
            const bool hasLegacy = !legacy.empty() && _wcsicmp(legacy.c_str(), dir.c_str()) != 0;
            const std::wstring ini = dir + L"\\config.ini";
            const std::wstring legacyIni = legacy + L"\\config.ini";
            bool portable;
            if (GetFileAttributesW(ini.c_str()) != INVALID_FILE_ATTRIBUTES) {
                portable = true;  // settings already there: use this folder, no write at all
            } else if (hasLegacy && GetFileAttributesW(legacyIni.c_str()) != INVALID_FILE_ATTRIBUTES) {
                // First start in portable mode: bring the old settings along.
                portable = CopyFileW(legacyIni.c_str(), ini.c_str(), TRUE) != FALSE;
            } else {
                // First run: create the (empty) config.ini; Config::Load fills in the template.
                HANDLE h = CreateFileW(ini.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
                portable = h != INVALID_HANDLE_VALUE;
                if (portable) CloseHandle(h);
            }
            if (portable) {
                if (hasLegacy) CopyIfMissing(legacy + L"\\calibration.txt", dir + L"\\calibration.txt");
                return dir;
            }
        }
    }

    if (!legacy.empty()) CreateDirectoryW(legacy.c_str(), nullptr);
    return legacy;
}

}  // namespace

const std::wstring& DataDirectory() {
    static const std::wstring dir = ChooseDataDirectory();  // decided once per run
    return dir;
}

std::vector<std::wstring> DolbyEndpoints() {
    std::vector<std::wstring> out;
    auto enumerator = winrt::create_instance<IMMDeviceEnumerator>(__uuidof(MMDeviceEnumerator));
    winrt::com_ptr<IMMDeviceCollection> devices;
    winrt::check_hresult(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, devices.put()));
    UINT count = 0;
    devices->GetCount(&count);
    for (UINT i = 0; i < count; ++i) {
        winrt::com_ptr<IMMDevice> dev;
        if (FAILED(devices->Item(i, dev.put()))) continue;
        LPWSTR id = nullptr;
        if (FAILED(dev->GetId(&id))) continue;
        std::wstring endpoint(id);
        CoTaskMemFree(id);
        try {
            if (!Read(endpoint).empty()) out.push_back(endpoint);
        } catch (...) {
            // No Dolby APO on this output.
        }
    }
    return out;
}

EndpointValues Read(const std::wstring& endpointId) {
    auto store = OpenUserStore(endpointId, false);
    EndpointValues values;
    for (const wchar_t* name : kKeys) {
        PROPERTYKEY key = ParseKey(name);
        PROPVARIANT v;
        PropVariantInit(&v);
        if (SUCCEEDED(store->GetValue(key, &v)) && v.vt == VT_BLOB) {
            values.push_back({name, std::vector<BYTE>(v.blob.pBlobData, v.blob.pBlobData + v.blob.cbSize)});
        }
        PropVariantClear(&v);
    }
    return values;
}

void Write(const std::wstring& endpointId, const EndpointValues& values) {
    auto store = OpenUserStore(endpointId, true);
    for (const Value& val : values) {
        PROPERTYKEY key = ParseKey(val.key);
        PROPVARIANT v;
        PropVariantInit(&v);
        v.vt = VT_BLOB;
        v.blob.cbSize = static_cast<ULONG>(val.blob.size());
        v.blob.pBlobData = const_cast<BYTE*>(val.blob.data());  // not owned: no PropVariantClear
        winrt::check_hresult(store->SetValue(key, v));
    }
    winrt::check_hresult(store->Commit());
}

Profile ActiveProfile(const std::wstring& endpointId) {
    for (const Value& v : Read(endpointId)) {
        if (v.key == kProfileKey && v.blob.size() > 1) {
            int n = v.blob[1];
            if (n >= 1 && n <= kProfileCount) return static_cast<Profile>(n);
        }
    }
    return Profile::None;
}

// ---- Calibration file -------------------------------------------------------
// One line per value: <profile>\t<endpoint>\t<key>\t<hex>

static std::wstring CalibrationPath() { return DataDirectory() + L"\\calibration.txt"; }

bool Calibration::Load() {
    data_.clear();
    FILE* f = nullptr;
    if (_wfopen_s(&f, CalibrationPath().c_str(), L"rt, ccs=UTF-8") != 0 || !f) return false;
    std::wstring line;
    wchar_t buf[4096];
    while (fgetws(buf, _countof(buf), f)) {
        line += buf;
        if (line.empty() || line.back() != L'\n') continue;  // long line, keep reading
        line.pop_back();
        size_t a = line.find(L'\t'), b = line.find(L'\t', a + 1), c = line.find(L'\t', b + 1);
        if (c != std::wstring::npos) {
            int p = _wtoi(line.substr(0, a).c_str());
            if (p >= 1 && p <= kProfileCount) {
                data_[p][line.substr(a + 1, b - a - 1)].push_back(
                    {line.substr(b + 1, c - b - 1), FromHex(line.substr(c + 1))});
            }
        }
        line.clear();
    }
    fclose(f);
    return !data_.empty();
}

bool Calibration::Save() const {
    std::wstring tmp = CalibrationPath() + L".tmp";
    FILE* f = nullptr;
    if (_wfopen_s(&f, tmp.c_str(), L"wt, ccs=UTF-8") != 0 || !f) return false;
    for (const auto& [p, snap] : data_)
        for (const auto& [endpoint, values] : snap)
            for (const Value& v : values)
                fwprintf(f, L"%d\t%s\t%s\t%s\n", p, endpoint.c_str(), v.key.c_str(), ToHex(v.blob).c_str());
    fclose(f);
    return MoveFileExW(tmp.c_str(), CalibrationPath().c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE;
}

const Snapshot* Calibration::Get(Profile p) const {
    auto it = data_.find(static_cast<int>(p));
    return it == data_.end() ? nullptr : &it->second;
}

bool Calibration::Covers(const std::wstring& endpointId) const {
    for (const auto& [p, snap] : data_)
        if (snap.find(endpointId) == snap.end()) return false;
    return !data_.empty();
}

}  // namespace dolby
