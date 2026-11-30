// A fight's events as text: every field of every event, for the hash, and
// each event as a line, for the runner and the dev screen.
#pragma once
#include <string>    // std::string, for the text
#include <vector>    // std::vector, for the events and a number's parts
#include "Event.h"
#include "Part.h"

namespace rules
{

// Every field of every event, in order, a line each, for Fight::hash().
// Chapter 11's fields, an event's status and pile, are written only for
// the events that carry them, so a fight with none of Chapter 11's things
// in it is written just as it was before them, and the golden record keeps
// its hash. Chapter 14's parts, by and id are never written, since they
// only explain the numbers the other fields hold, as Fight.h says, so the
// golden records keep their hashes with them too. FightState::describe() is
// in Describe.cpp too
std::string eventsText(const std::vector<Event>& events);

// One event as a line of text, with no "\n", for the runner's report and the
// dev screen, which show every event just as it is: its kind, padded to 16
// characters; who it's about, as "hero" or "enemy 0", padded to 8; and its
// amount; then the Guard a hit took, the card, the status and the pile, for
// the events that have them. From Chapter 14, a Damaged or a GuardGained
// event has who acted, the id of what made it, when something did, and its
// parts too, as in "Damaged          who=hero     amount=1 blocked=4
// by=enemy 0 id=swoop parts=[base 3, might 2]"
std::string eventLine(const Event& event);

// A number's parts as text, with ", " between them: each part's kind, or for
// a Status part its status, with a Perk part's id after it, and then its
// amount, as in "base 5, might 2, shaken -2, perk night_eyes 2, floor 1"
std::string partsLine(const std::vector<Part>& parts);

}
