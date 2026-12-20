#pragma once
#include <string>
#include <vector>
#include "profiles.h"

// Next to the exe (portable), or %LOCALAPPDATA%\DolbySwitch\config.ini when that is not writable
struct Config {
    bool autoMode = true;
    bool notifications = true;
    int pollMs = 2000;       // how often Auto mode looks at the app in front
    int stableMs = 4000;     // how long a game (or its absence) must last before switching

    // Lowercase executable names: always a game / never a game.
    std::vector<std::wstring> games, notGames;

    // History kept across restarts (see history.h): the last two profiles picked by hand,
    // what Dolby applied at the last change, and whether that one came from Auto mode. 0 = none.
    int lastProfile = 0;
    int previousProfile = 0;
    int activeProfile = 0;
    int activeWasAuto = 0;

    void Load();
    void Save() const;
    static std::wstring Path();
};
