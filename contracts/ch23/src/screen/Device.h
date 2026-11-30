// What the computer the game runs on allows, which differs between a
// program of its own and a page in a browser, as docs/PLATFORM.md says. The
// game fills it in from the platform and hands it to the screens that need
// it, so no screen asks which one it's in, and the tests can try both
#pragma once

namespace screen
{

// What the computer allows. As it starts, it's what Windows allows
struct Device
{
    bool canQuit = true;              // a Quit button can close the game
    bool fullScreenKey = true;        // Alt+Enter switches full screen
    bool soundWaitsForClick = false;  // nothing is heard before the first
                                      // click or key
    bool uprightNote = false;         // a window taller than it's wide
                                      // shows only a note to turn it, as a
                                      // phone held upright needs
};

}
