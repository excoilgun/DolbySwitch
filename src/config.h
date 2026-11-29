#pragma once
#include <string>
#include <vector>
#include "profiles.h"

// %LOCALAPPDATA%\DolbySwitch\config.ini
struct Config {
    bool autoMode = true;
    bool notifications = true;
    int pollMs = 2000;       // how often Auto mode looks at the app in front
    int stableMs = 4000;     // how long a game (or its absence) must last before switching

    // Lowercase executable names: always a game / never a game.
    std::vector<std::wstring> games, notGames;

    void Load();
    void Save() const;
    static std::wstring Path();
};
