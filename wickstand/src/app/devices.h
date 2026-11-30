// What each device the game is built for allows, as the app fills in the
// flow's Device: Windows allows everything, and a browser allows less. The
// tests read the game's own too, so that they expect of the program only
// what its device allows.
#pragma once

#include "flow/device.h"

// What a browser allows: only closing the tab ends the game, so it can't
// quit; no sound plays there before a key or a button is pressed; and the
// game's program has no folder of its own to save records beside, so the
// dev screen hands each one to the player as a download.
inline constexpr Device kBrowser{.canQuit = false,
                                 .soundWaitsForPress = true,
                                 .recordsDownload = true};

#ifdef __EMSCRIPTEN__
// What the device the game is built for allows: a browser's.
inline constexpr Device kThisDevice = kBrowser;
#else
// What the device the game is built for allows: Windows allows everything.
inline constexpr Device kThisDevice{};
#endif
