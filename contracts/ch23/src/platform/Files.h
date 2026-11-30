// Saving the game's files and reading them back, each written in full
// beside the old one before it takes the old one's place, so a save is
// never cut off, and the path of a file or folder next to the program.
// Every save the game writes or reads goes through here, as
// docs/PLATFORM.md says, so the browser can keep them in its own storage
#pragma once
#include <optional>  // std::optional, for a save that isn't there
#include <string>    // std::string, for the folder, the file's name and text
#include <vector>    // std::vector, for files saved together

namespace platform
{

// A file to save: its name in its folder, and its text
struct TextFile
{
    std::string name;
    std::string text;
};

// Saves these files in this folder, next to the program, and makes the
// folder first if it isn't there. Each is written in full to a new file
// beside it, with .new after its name, and put on the disk, and only once
// every one has been written do they take the old files' places, one after
// another. So a crash or a power cut leaves each file as it was or as it's
// saved now, never cut off. But each takes its old file's place on its
// own, so the files may not agree: a crash or a power cut can come between
// two of those last steps, and one that can't take its old file's place,
// as when another program holds it open, leaves that file as it was while
// the rest take theirs. What must agree belongs in one file. Returns
// false, and logs why, if any of them can't be saved
bool saveTexts(const std::string& folder, const std::vector<TextFile>& files);

// Saves text in a file in this folder, next to the program, as saveTexts()
// saves each file, so the file is replaced whole or left as it was.
// Returns false, and logs why, if it can't
bool saveText(const std::string& folder, const std::string& name,
              const std::string& text);

// The text of a save with this name in this folder, as saveText() or
// saveTexts() saved it, or nothing if there's no such save or it can't be
// read. It's a file next to the program on Windows, and an entry in the
// browser's own storage in a browser
std::optional<std::string> loadText(const std::string& folder,
                                    const std::string& name);

// The path of a file or folder with this name next to the program, in
// UTF-8. If the program's folder can't be found, it logs why and gives back
// the name alone, which is then looked for in the current folder
std::string besideProgram(const std::string& name);

}
