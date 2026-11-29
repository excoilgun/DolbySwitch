#pragma once
#include <windows.h>

// Numbering matches the value Dolby Access stores in the effects property store
// ({e36464a1-2f4b-440b-a776-8b32b26a7f01},1): 1 = Game ... 7 = Custom 3.
enum class Profile : int {
    None = 0,
    Game = 1,
    Movie = 2,
    Music = 3,
    Voice = 4,
    Custom1 = 5,
    Custom2 = 6,
    Custom3 = 7,
};

constexpr int kProfileCount = 7;

struct ProfileInfo {
    Profile id;
    const wchar_t* dolbyType;  // "Type" in Dolby Access settings ("Game", "Custom1"...)
    const wchar_t* uiaKey;     // suffix of the AutomationId in the Dolby Access UI
    const wchar_t* nameEn;
    const wchar_t* nameFr;
    COLORREF color;
};

inline const ProfileInfo kProfiles[kProfileCount] = {
    {Profile::Game,    L"Game",    L"game",    L"Game",     L"Jeu",          RGB(124, 58, 237)},
    {Profile::Movie,   L"Movie",   L"movie",   L"Movie",    L"Film",         RGB(229, 72, 77)},
    {Profile::Music,   L"Music",   L"music",   L"Music",    L"Musique",      RGB(18, 165, 148)},
    {Profile::Voice,   L"Voice",   L"voice",   L"Voice",    L"Voix",         RGB(62, 99, 221)},
    {Profile::Custom1, L"Custom1", L"custom1", L"Custom 1", L"Préférence 1", RGB(247, 107, 21)},
    {Profile::Custom2, L"Custom2", L"custom2", L"Custom 2", L"Préférence 2", RGB(247, 107, 21)},
    {Profile::Custom3, L"Custom3", L"custom3", L"Custom 3", L"Préférence 3", RGB(247, 107, 21)},
};

inline const ProfileInfo* InfoOf(Profile p) {
    int i = static_cast<int>(p);
    return (i >= 1 && i <= kProfileCount) ? &kProfiles[i - 1] : nullptr;
}
