#pragma once
#include <string>    // std::string, for a file's name and text, and problems

namespace platform
{

// The folder the game saves in, which is in the program's own folder
constexpr const char* SAVES_FOLDER = "saves";

// Saves this text in the saves folder, in a file with this name, making the
// folder first if it isn't there, and replacing any file with that name.
// Returns "" if that worked, or what went wrong
std::string saveText(const std::string& name, const std::string& text);

}
