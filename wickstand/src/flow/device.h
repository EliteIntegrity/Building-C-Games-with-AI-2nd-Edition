// What the device the game is played on allows, which only the app knows
// and fills in, so that the flow and the look never ask which computer
// they're on, and the tests can try the flow on each.
#pragma once

// What the device allows. Its defaults allow everything, as Windows does.
// The app fills one in for the device it's built for, in src/app/devices.h,
// and a browser allows less: closing its tab ends the game, it plays no
// sound before a key or a button is pressed, and the game's program has no
// folder of its own there, so a record is handed to the player instead.
struct Device {
    bool canQuit = true;              // whether the game can quit, so the
                                      // screens show their quit lines
    bool soundWaitsForPress = false;  // whether no sound may play until a
                                      // key or a mouse button is pressed
    bool recordsDownload = false;     // whether the dev screen hands a
                                      // record to the player as a
                                      // download, rather than saving it
                                      // beside the game's program
};
