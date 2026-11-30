// The two volumes, from Chapter 20, the effects' and the music's, which
// from Chapter 30 the settings screen changes, and the game keeps
// between runs, with the Field Journal after them in the settings'
// save from Chapter 28.
#pragma once
#include <string>    // std::string, for the volumes as text
#include "sound/Sound.h"
#include "words/Journal.h"

namespace screen::run
{

// From Chapter 20: the two volumes, which the title changed until Chapter
// 30's settings screen did, and the game keeps between runs, in its saves
// folder. Each is a percentage of each file's own level: the effects',
// every cue and loop, and the music's. They start as Sound.h says, and
// change by VOLUME_STEP at a time, from 0 to 100
struct Volumes
{
    int effects = sound::EFFECTS_VOLUME;
    int music = sound::MUSIC_VOLUME;

    bool operator==(const Volumes&) const = default;
};

// How much one click changes a volume by, from Chapter 30 on the settings
// screen
constexpr int VOLUME_STEP = 10;

// The volumes with one of them changed by this much, kept from 0 to 100
Volumes louder(const Volumes& volumes, bool music, int by);

// The volumes as the game saves them, a line each, as in
//
//     effects 80
//     music 60
std::string volumesText(const Volumes& volumes);

// The volumes this text says, as volumesText() writes them, each kept from
// 0 to 100. One it doesn't say, or says wrongly, is as it starts
Volumes volumesFrom(const std::string& text);

// From Chapter 28: the settings' save, as the game keeps it whole: the
// volumes, as volumesText() writes them, and then the Field Journal, as
// words::journalText() does, so a journal that has met nothing saves the
// volumes alone, as before, as docs/JOURNAL.md says. volumesFrom() and
// words::journalFrom() each read their own lines back from it
std::string settingsText(const Volumes& volumes,
                         const words::Journal& journal);

}
