// The checks that every number's parts add up to it, from Chapter 14,
// and come as Part.h says.
#pragma once
#include <vector>    // std::vector, for a number's parts
#include "doctest/doctest.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "rules/Part.h"
#include "rules/Status.h"

// From Chapter 14: the checks that every number's parts add up to it, and
// come as Part.h says. checkEventsAddUp() makes checkEventParts() for every
// event of every fight it follows, and Chapter 14's tests make them too. They
// check what any parts must be, not what a test's own fight makes, which its
// own checks say. Each fails the test once for each thing that's wrong, and
// makes no assertion of what's right, so that following thousands of events
// stays quick

// Checks a number's parts as Part.h gives them, whatever the number: in the
// order of their kinds, the Status parts in the order of STATUSES, with at
// most one Base, one Dark and one Floor part, and no part of 0 but a Base. A
// Floor comes only when the parts before it add up to less than 0, and
// brings them up to 0, and without one, they never do. Only a Status part
// has a status other than Might, and only a Perk part has an id, which it
// always has. It gives back what the parts add up to
int checkParts(const std::vector<rules::Part>& parts);

// The fight just before an event, as its events told it, which the event's
// parts are checked against
struct Before
{
    int light = 0;
    int enemies = 0;                  // how many enemies the fight holds
    int health = 0;                   // of the one the event is about
    int guard = 0;                    // of the one the event is about
    rules::StatusPoints statuses;     // of the one the event is about
    rules::StatusPoints byStatuses;   // of the one the event's by names
};

// Checks an event's parts, its by and its id against the fight just before
// it. A Damaged event's parts are a hit's or a Bleed's, and a GuardGained
// event's a Guard's, each checked with checkParts() and as Fight.h counts
// them: a Base part first, but for a Bleed's one part, its Bleed; each
// status's part as the statuses were; a Dark part only for an enemy's hit on
// the hero in the Dark, and Perk parts only for the hero's hits there; and
// the hit's blocked and amount just what Guard and health took of what the
// parts add up to. Its by is the hero or an enemy in the fight, a Bleed's by
// is its holder and it has no id, and a GuardGained's amount is what its
// parts add up to. From Chapter 28, a LightChanged has no parts, and its by
// is the hero or an enemy in the fight, as Event.h says. Any other event
// has no parts, by HERO and no id
void checkEventParts(const rules::Event& event, const Before& before);

// Checks that each intention the fight's View shows has parts that add up to
// its number, with checkParts(): a Base part first, and the statuses' parts
// as a hit's on the hero, or a Guard's, would have them now, with no Dark or
// Perk part. An intention with no number has no parts
void checkIntentionParts(const rules::Fight& fight);
