// Whether the game runs in a browser, from Chapter 23: the only place in the
// game that knows. A shared header, as docs/PLATFORM.md says.
#pragma once

namespace platform
{

// From Chapter 23: whether the game runs in a browser, on a computer or a
// phone, rather than as a program on Windows. It's the only place in the
// game that knows, so nothing else tests what it's built for: the platform
// asks it, to keep the saves where the browser keeps them, and the game asks
// it, to hand the screens the Device that says what the browser changes,
// screen::BROWSER_DEVICE, and to make only the saves a browser keeps, as
// docs/PLATFORM.md says. The screens and the sound never ask it, and the
// include check holds them to that. It's the same for the whole of a run of
// the program, and false in every build for Windows
bool inBrowser();

}
