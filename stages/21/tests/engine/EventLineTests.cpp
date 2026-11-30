// Our own tests of rules::eventLine() and rules::partsLine(), which write
// each event as the runner prints it and the dev screen shows it, with where
// each hit and Guard came from and its parts, so the two show a bug found
// on the dev screen just as its replay in the runner does
#include <string>    // std::string, for the lines
#include <vector>    // std::vector, for a number's parts
#include "doctest/doctest.h"
#include "rules/Describe.h"
#include "rules/Event.h"
#include "rules/Part.h"
#include "../contracts/TestHelpers.h"

using namespace rules;

TEST_CASE("partsLine() writes each part, its status or its id, and amount")
{
    CHECK(partsLine({}).empty());
    CHECK(partsLine({basePart(5)}) == "base 5");
    CHECK(partsLine({basePart(0), statusPart(Status::Might, 2),
                     statusPart(Status::Shaken, -2),
                     statusPart(Status::Exposed, 2), darkPart(),
                     perkPart("night_eyes", 2), floorPart(1)}) ==
          "base 0, might 2, shaken -2, exposed 2, dark 2, "
          "perk night_eyes 2, floor 1");
    CHECK(partsLine({statusPart(Status::Bleed, 4)}) == "bleed 4");
    CHECK(partsLine({basePart(6), statusPart(Status::Footing, 2)}) ==
          "base 6, footing 2");
}

TEST_CASE("eventLine() lines up an event's fields, as the runner prints them")
{
    // An event with none of Chapter 14's fields is written as the runner
    // wrote it before them
    Event drew{EventKind::Drew, HERO, 0, 0, Card{"brace", 3}};
    CHECK(eventLine(drew) ==
          "Drew             who=hero     amount=0 card=brace#3");
    Event changed{EventKind::StatusChanged, 1, 2};
    changed.status = Status::Might;
    CHECK(eventLine(changed) ==
          "StatusChanged    who=enemy 1  amount=2 status=might");
    Event added{EventKind::CardAdded, HERO, 0, 0, Card{"rock", 12}};
    added.pile = Pile::DiscardPile;
    CHECK(eventLine(added) ==
          "CardAdded        who=hero     amount=0 card=rock#12 "
          "pile=discard_pile");
    CHECK(eventLine(Event{EventKind::HealthSet, 0, 5}) ==
          "HealthSet        who=enemy 0  amount=5");

    // A hit and a Guard say who acted, what made them, and their parts
    Event hit{EventKind::Damaged, HERO, 1, 4};
    hit.parts = {basePart(3), statusPart(Status::Might, 2)};
    hit.by = 1;
    hit.id = "swoop";
    CHECK(eventLine(hit) ==
          "Damaged          who=hero     amount=1 blocked=4 by=enemy 1 "
          "id=swoop parts=[base 3, might 2]");
    Event guard{EventKind::GuardGained, 0, 3};
    guard.parts = {basePart(3)};
    guard.by = 0;
    CHECK(eventLine(guard) ==
          "GuardGained      who=enemy 0  amount=3 by=enemy 0 "
          "parts=[base 3]");
}
