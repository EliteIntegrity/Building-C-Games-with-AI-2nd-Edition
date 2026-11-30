// The settings, from Chapter 30: the two volumes, the card table's pace and
// full screen, as the settings screen changes them and settings.txt keeps
// them, as docs/PLATFORM.md says. Part of Chapter 30's contract.
#pragma once
#include <string>    // std::string, for the settings as text
#include "Volumes.h"
#include "screen/Pace.h"
#include "words/Journal.h"

namespace screen::run
{

// From Chapter 30: the settings, which the settings screen changes and the
// game keeps between runs, in settings.txt, with the Field Journal after
// them: the two volumes, from Chapter 20, the card table's pace, and
// whether the game is full screen. A Settings made with none set is as the
// game starts the first time: the volumes as Sound.h says, the normal pace,
// and in its window
struct Settings
{
    Volumes volumes;
    Pace pace = Pace::Normal;
    bool fullScreen = false;

    bool operator==(const Settings&) const = default;
};

// From Chapter 30: the settings' save, as the game keeps it whole: the
// volumes, as volumesText() writes them, then a line for the pace, "pace
// normal" or "pace fast", and one for full screen, "full_screen on" or
// "full_screen off", and then the Field Journal, as words::journalText()
// writes it, as in
//
//     effects 80
//     music 60
//     pace fast
//     full_screen off
//     met pale_crawler
//
// So volumesFrom() and words::journalFrom() still read their own lines
// from it, passing the others by, as docs/JOURNAL.md says
std::string settingsText(const Settings& settings,
                         const words::Journal& journal);

// From Chapter 30: the settings this text says, as settingsText() writes
// them: the volumes as volumesFrom() reads them, and the pace and full
// screen from their lines. A line it doesn't know, the Field Journal's
// among them, it passes by; and one it doesn't find, or that says anything
// but what settingsText() writes, is as the game starts the first time, so
// a save from before Chapter 30, with the volumes and the journal alone,
// plays at the normal pace, in a window
Settings settingsFrom(const std::string& text);

}
