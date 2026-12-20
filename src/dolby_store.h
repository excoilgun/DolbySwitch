#pragma once
// Direct access to the Dolby audio processing parameters stored by Windows.
//
// Dolby Access (through its CapxComponent.dll) writes three values per audio output in the
// "User" store of the Dolby APO, using the Windows 11 APO settings framework
// (IAudioSystemEffectsPropertyStore, APO CLSID {45da5c30-2837-4ac4-b1e2-50acc3865974}).
// The audio engine is notified on Commit(), so writing those values switches the profile live.

#include <windows.h>
#include <map>
#include <string>
#include <vector>
#include "profiles.h"

namespace dolby {

struct Value {
    std::wstring key;            // "{fmtid},pid"
    std::vector<BYTE> blob;      // VT_BLOB content
};
using EndpointValues = std::vector<Value>;

// endpoint id ("{0.0.0.00000000}.{guid}") -> values
using Snapshot = std::map<std::wstring, EndpointValues>;

// Active render endpoints where the Dolby APO store can be opened.
std::vector<std::wstring> DolbyEndpoints();

// Read the 3 profile values of an endpoint. Throws on failure.
EndpointValues Read(const std::wstring& endpointId);

// Write values and commit. Throws on failure.
void Write(const std::wstring& endpointId, const EndpointValues& values);

// Profile currently applied on an endpoint (Profile::None if unknown).
Profile ActiveProfile(const std::wstring& endpointId);

// Calibration: the values of each profile for each endpoint, saved on disk.
class Calibration {
public:
    bool Load();
    bool Save() const;
    bool Empty() const { return data_.empty(); }
    void Set(Profile p, Snapshot s) { data_[static_cast<int>(p)] = std::move(s); }
    const Snapshot* Get(Profile p) const;
    bool Covers(const std::wstring& endpointId) const;

private:
    std::map<int, Snapshot> data_;
};

// Where config.ini and calibration.txt live: next to the exe (portable) when that folder is
// writable, otherwise %LOCALAPPDATA%\DolbySwitch.
const std::wstring& DataDirectory();

}  // namespace dolby
