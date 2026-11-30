// Which of the two ways the game runs it's running in: as a program of its
// own, or as a page in a browser. It's the only place in the game that
// knows, as docs/PLATFORM.md says
#pragma once

namespace platform
{

// Whether the game is a page in a browser, where it can't quit, has no
// Alt+Enter, and is heard only from the first click or key, rather than a
// program of its own
bool inBrowser();

}
