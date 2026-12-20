#pragma once
#include "profiles.h"

// Remembers the last two profiles picked by hand so a click on the tray icon can flip
// between them, including across restarts. Switches made by Auto mode never enter this
// history: they only move `current`.
struct History {
    Profile current = Profile::None;  // profile Dolby applies right now (may be an Auto pick)
    Profile last = Profile::None;     // most recent profile picked by hand
    Profile prev = Profile::None;     // the one picked by hand before that
    bool currentWasAuto = false;      // current was chosen by Auto mode, not by hand

    static bool Valid(Profile p) {
        const int v = static_cast<int>(p);
        return v >= 1 && v <= kProfileCount;
    }

    // A profile picked by hand: tray menu, tray click, or changed in Dolby Access itself.
    void Manual(Profile p) {
        if (p == Profile::None) return;
        current = p;
        currentWasAuto = false;
        if (p == last) return;
        prev = last;
        last = p;
    }

    // A switch made by Auto mode: only follows what is active, never enters the history.
    void Auto(Profile p) {
        current = p;
        currentWasAuto = true;
    }

    // Startup: `active` is what Dolby applies now, the rest is what the last run saved.
    // Returns true when the saved state should be written back.
    bool Restore(Profile active, Profile savedLast, Profile savedPrev, Profile savedActive, bool savedWasAuto) {
        current = active;
        currentWasAuto = false;
        last = Valid(savedLast) ? savedLast : Profile::None;
        prev = Valid(savedPrev) && savedPrev != last ? savedPrev : Profile::None;
        if (active == Profile::None) return false;  // no audio output ready yet: keep the saved pair
        if (savedWasAuto && active == savedActive) {
            currentWasAuto = true;                  // still the Auto pick from the last run
            return true;
        }
        if (active != last) {                       // picked in Dolby Access while we were closed
            prev = last;
            last = active;
        }
        return true;
    }

    // What a click on the tray icon should switch to.
    Profile Target() const {
        if (current == last) {
            if (prev != Profile::None && prev != current) return prev;
        } else if (last != Profile::None) {
            return last;                            // e.g. Auto changed it: back to the last manual pick
        }
        return current == Profile::Music ? Profile::Custom1 : Profile::Music;
    }
};
