#pragma once
#include <windows.h>
#include "profiles.h"

// Draws the notification-area icon: a rounded tile in the profile's colour with its symbol,
// and a small badge when Auto mode is on.
HICON MakeTrayIcon(Profile p, bool autoMode, UINT dpi);
