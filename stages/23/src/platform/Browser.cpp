// How the game tells whether it runs in a browser, as Browser.h says: on
// Windows, it never does.
#include "Browser.h"

namespace platform
{

// Every build for Windows answers false. Chapter 24's build for the
// browser gives the browser's answer, here and nowhere else
bool inBrowser()
{
    return false;
}

}
