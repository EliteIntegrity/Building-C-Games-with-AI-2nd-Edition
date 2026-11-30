// The game's version, from Chapter 30, as docs/SHIP.md says: shown on the
// title, written in every log and save that names one, and in the release
// folders' names. A shared header.
#pragma once

namespace game
{

// From Chapter 30: the game's version, three whole numbers with dots
// between them, as in "1.0.0", raised for each release, as docs/SHIP.md
// says: the first for a release that can't carry on the last one's runs,
// the second for one that adds to the game, and the third for one that only
// mends it. It isn't the rules' version, rules::RULES_VERSION, which a
// record names and the runner checks, and it never goes in a record, so a
// release that changes no rule replays every record it did
constexpr const char* VERSION = "1.0.0";

}
