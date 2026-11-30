// How the two volumes change, and are written and read as text, and from
// Chapter 28 the settings' save with the journal after them, as Volumes.h
// says.
#include "Volumes.h"
#include <algorithm>   // std::clamp, to keep a volume in range
#include <sstream>     // std::istringstream, to read the saved text

namespace screen::run
{

namespace
{

// The least and the most a volume can be
constexpr int LEAST = 0;
constexpr int MOST = 100;

}

Volumes louder(const Volumes& volumes, bool music, int by)
{
    Volumes changed = volumes;
    int& volume = music ? changed.music : changed.effects;
    volume = std::clamp(volume + by, LEAST, MOST);
    return changed;
}

std::string volumesText(const Volumes& volumes)
{
    return "effects " + std::to_string(volumes.effects) + "\nmusic " +
           std::to_string(volumes.music) + "\n";
}

Volumes volumesFrom(const std::string& text)
{
    Volumes volumes;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line))
    {
        std::istringstream words(line);
        std::string name;
        int value = 0;
        if (!(words >> name >> value) || (name != "effects" && name != "music"))
        {
            continue;
        }
        (name == "music" ? volumes.music : volumes.effects) =
            std::clamp(value, LEAST, MOST);
    }
    return volumes;
}

std::string settingsText(const Volumes& volumes,
                         const words::Journal& journal)
{
    return volumesText(volumes) + words::journalText(journal);
}

}
