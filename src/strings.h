#pragma once
#include <windows.h>
#include "profiles.h"

// UI text in English and French, picked from the Windows display language.
struct Strings {
    const wchar_t* appName;
    const wchar_t* autoMode;
    const wchar_t* detected;        // "Detected: %s (%s)"
    const wchar_t* noGame;
    const wchar_t* openDolby;
    const wchar_t* recalibrate;
    const wchar_t* startWithWindows;
    const wchar_t* notifications;
    const wchar_t* quit;
    const wchar_t* switchedTo;      // "Profile: %s"
    const wchar_t* autoSwitchedTo;  // "Auto: %s (%s)"
    const wchar_t* autoOn;
    const wchar_t* autoOff;
    const wchar_t* manualDisablesAuto;
    const wchar_t* firstRunTitle;
    const wchar_t* firstRunText;
    const wchar_t* calibrating;
    const wchar_t* calibrationDone; // "%s audio outputs"
    const wchar_t* calibrationFailed;
    const wchar_t* newOutput;
    const wchar_t* dolbyMissing;
    const wchar_t* hotkeyTaken;     // "Ctrl+Alt+%s"
    const wchar_t* errorPrefix;
    const wchar_t* busy;
    const wchar_t* unsupportedOs;
};

inline const Strings kEn = {
    L"DolbySwitch",
    L"Auto mode",
    L"Detected: %s (%s)",
    L"no game",
    L"Open Dolby Access",
    L"Recalibrate profiles...",
    L"Start with Windows",
    L"Notifications",
    L"Quit",
    L"Profile: %s",
    L"Auto: %s (%s)",
    L"Auto mode on",
    L"Auto mode off",
    L"Manual choice: Auto mode turned off",
    L"DolbySwitch - first launch",
    L"DolbySwitch needs to read your 7 Dolby profiles once.\n\n"
    L"Dolby Access will open for about 25 seconds and go through each profile by itself. "
    L"Please don't touch it until it closes.\n\nAfter that, switching happens without opening Dolby Access.",
    L"Reading your Dolby profiles (Dolby Access will open for ~25 s)...",
    L"Calibration done: %s audio outputs",
    L"Calibration failed: %s",
    L"New audio output detected. Click to recalibrate so DolbySwitch can drive it too.",
    L"Dolby Access is not installed. Install it from the Microsoft Store, set up Dolby Atmos, then start DolbySwitch again.",
    L"Ctrl+Alt+%s is already used by another app",
    L"Error: %s",
    L"Calibration in progress...",
    L"DolbySwitch needs Windows 11 22H2 or later.",
};

inline const Strings kFr = {
    L"DolbySwitch",
    L"Mode Auto",
    L"Détecté : %s (%s)",
    L"aucun jeu",
    L"Ouvrir Dolby Access",
    L"Recalibrer les profils...",
    L"Lancer au démarrage de Windows",
    L"Notifications",
    L"Quitter",
    L"Profil : %s",
    L"Auto : %s (%s)",
    L"Mode Auto activé",
    L"Mode Auto désactivé",
    L"Choix manuel : mode Auto désactivé",
    L"DolbySwitch - premier lancement",
    L"DolbySwitch doit lire une fois vos 7 profils Dolby.\n\n"
    L"Dolby Access va s'ouvrir environ 25 secondes et passer tout seul sur chaque profil. "
    L"Ne touchez à rien jusqu'à ce qu'il se ferme.\n\nEnsuite, le changement de profil se fait sans ouvrir Dolby Access.",
    L"Lecture de vos profils Dolby (Dolby Access s'ouvre ~25 s)...",
    L"Calibration terminée : %s sorties audio",
    L"Échec de la calibration : %s",
    L"Nouvelle sortie audio détectée. Cliquez pour recalibrer afin que DolbySwitch la pilote aussi.",
    L"Dolby Access n'est pas installé. Installez-le depuis le Microsoft Store, activez Dolby Atmos, puis relancez DolbySwitch.",
    L"Ctrl+Alt+%s est déjà utilisé par une autre app",
    L"Erreur : %s",
    L"Calibration en cours...",
    L"DolbySwitch nécessite Windows 11 22H2 ou plus récent.",
};

// Set from config.ini ([General] Language=auto|en|fr) at startup.
enum class Language { Auto, English, French };
inline Language g_language = Language::Auto;

inline bool IsFrench() {
    if (g_language != Language::Auto) return g_language == Language::French;
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH;
}

inline const Strings& S() { return IsFrench() ? kFr : kEn; }

inline const wchar_t* ProfileName(Profile p) {
    const ProfileInfo* i = InfoOf(p);
    if (!i) return L"?";
    return IsFrench() ? i->nameFr : i->nameEn;
}
