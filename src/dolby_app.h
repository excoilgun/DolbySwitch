#pragma once
// Everything that touches the Dolby Access app itself:
//  - its private settings hive (settings.dat), so the app shows our profile when it starts;
//  - its window, through UI Automation, so an open Dolby Access updates live;
//  - calibration, which lets Dolby Access write each profile once so we can record it.

#include <functional>
#include <string>
#include "dolby_store.h"
#include "profiles.h"

namespace dolby_app {

bool IsInstalled();

// Make Dolby Access remember `p` as its selected profile (read at its next start).
bool SetRememberedProfile(Profile p);

// If the Dolby Access window is open on its sound settings page, select `p` there.
// Returns true if the window was found and the profile selected.
bool SelectInOpenWindow(Profile p);

bool IsWindowOpen();

void Open();  // opens Dolby Access on its sound settings page

// Opens Dolby Access, selects every profile in turn and records what it writes.
// Restores the previous profile and closes the app if it was closed before.
int Calibrate(dolby::Calibration& out);  // returns the number of audio outputs recorded; throws on error

}  // namespace dolby_app
