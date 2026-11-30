// From Chapter 30's seams, what the platform says of the program's folder:
// its path taken out of what it says, so a file in it is named from there.
#pragma once
#include <string>    // std::string, for what's said and the folder

namespace platform
{

// From Chapter 30's seams: this text with this folder taken out wherever
// it's named, either separator the same as the other and ignoring case,
// so a file in it is named from there, as saves\run.txt is. A folder's
// path that doesn't end with a separator is given one, and an empty one
// takes nothing out. The crash log says the error so, as Crash.h says, and
// from Chapter 30's seams, so does what goes wrong with a save, so the
// screens that say so name no folder of the player's beyond the program's
std::string withoutFolder(const std::string& text, std::string folder);

// From Chapter 30's seams: the program's folder, as SDL_GetBasePath()
// gives it, or "" in a browser, which has none, or where it can't be found
std::string programFolder();

}
