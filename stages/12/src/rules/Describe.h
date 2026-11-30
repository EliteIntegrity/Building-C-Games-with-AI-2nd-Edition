#pragma once
#include <string>    // std::string, for the text
#include <vector>    // std::vector, for the events
#include "Event.h"

namespace rules
{

// Every field of every event, in order, a line each, for Fight::hash().
// Chapter 11's fields, an event's status and pile, are written only for
// the events that carry them, so a fight with none of Chapter 11's things
// in it is written just as it was before them, and the golden record keeps
// its hash. FightState::describe() is in Describe.cpp too
std::string eventsText(const std::vector<Event>& events);

}
