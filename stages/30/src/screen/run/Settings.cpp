// How the settings are written and read as text, as Settings.h says:
// the volumes, the card table's pace and full screen, with the Field
// Journal after them.
#include "Settings.h"
#include <sstream>   // std::istringstream, to read the saved text

// From Chapter 30, the settings as settings.txt keeps them: the volumes,
// the pace and full screen, each a line, and the Field Journal after them

namespace screen::run
{

std::string settingsText(const Settings& settings,
                         const words::Journal& journal)
{
    return volumesText(settings.volumes) + "pace " +
           (settings.pace == Pace::Fast ? "fast" : "normal") +
           "\nfull_screen " + (settings.fullScreen ? "on" : "off") + "\n" +
           words::journalText(journal);
}

Settings settingsFrom(const std::string& text)
{
    Settings settings;
    settings.volumes = volumesFrom(text);

    // Each line that's a pace's or full screen's, and says what
    // settingsText() writes, sets it; any other is passed by
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (line == "pace normal" || line == "pace fast")
        {
            settings.pace = line == "pace fast" ? Pace::Fast : Pace::Normal;
        }
        else if (line == "full_screen on" || line == "full_screen off")
        {
            settings.fullScreen = line == "full_screen on";
        }
    }
    return settings;
}

}
