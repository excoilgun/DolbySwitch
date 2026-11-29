#pragma once
// Auto mode: Game while you play, Music the rest of the time.
// Movie, Voice and the Custom profiles are only chosen by hand.
//
// A game is the app in front when it is in Xbox Game Bar's list of detected games, installed in
// a game library folder, in your own list, or a fullscreen app that is not a browser, player or
// known tool. A game that was in front in the last minute and is still running keeps Game.

#include <windows.h>
#include <string>
#include "config.h"
#include "profiles.h"

struct Detection {
    Profile profile = Profile::None;
    std::wstring reason;  // game executable, empty for Music
};

class AutoDetector {
public:
    explicit AutoDetector(const Config& config);
    ~AutoDetector();
    Detection Detect();
    std::wstring Explain();  // details for `DolbySwitch.exe --detect`

private:
    struct Impl;
    Impl* impl_;
};
