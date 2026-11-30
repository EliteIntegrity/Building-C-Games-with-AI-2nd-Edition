// How the game tells whether it runs in a browser, as Browser.h says: on
// Windows, it never does, and in the browser's build, from Chapter 24, it
// always does.
#include "Browser.h"

namespace platform
{

// Every build for Windows answers false, and every build made with
// Emscripten, which is the browser's, true, here and nowhere else
bool inBrowser()
{
#ifdef __EMSCRIPTEN__
    return true;
#else
    return false;
#endif
}

}
