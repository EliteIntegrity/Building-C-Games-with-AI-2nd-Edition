// What an upgrade's card says of its number: what it is now, and what it
// will be if the card is taken, worked out from the run's numbers in
// rules/tuning.h and the world as it stands, with the levels already taken.
// It uses no SDL, so a test can check every number a card shows against
// what the rules make of the same levels.
#pragma once

#include <string>

#include "rules/tuning.h"
#include "rules/world.h"

// The look's own names for what its cards say, kept apart from every other
// part's, since they're in no part's front.
namespace cards {

// What a card shows of its upgrade's number, each as it's written on the
// card: what it is now, and what it will be once the card is taken.
struct Change {
    std::string now;   // what the number is now
    std::string next;  // what it will be once the card is taken
};

// Returns what a card for an upgrade shows of its number, in the world as
// it stands and by the numbers in tuning:
// - Quick Hands: the seconds between swings;
// - Heavy Pick: the damage a swing deals;
// - Bright Lamp: how far the light reaches, as it settles at this time in
//   the run, without the flare of a new level or the dip of a hurt;
// - Wide Swing: how many degrees a swing sweeps, a full circle at most;
// - Long Haft: how far the pick reaches;
// - Light Boots: how fast the caver walks;
// - Stout Heart and Field Dressing: the caver's health out of its most, as
//   the HUD shows it, such as 23/50;
// - Lodestone: how near a spark must be to fly to the caver;
// - Hot Wick: the health a second that creatures in the light's heart lose;
// - Backswing: how many swings the pick makes each time, 1 or 2;
// - Second Wind: the health the caver heals a minute.
Change changeOf(Upgrade upgrade, const World& world, const Tuning& tuning);

// Writes a number as a card shows it, to two decimal places at most and
// without the zeros at the end, such as 12, 15.6 or 0.89.
std::string numberText(float value);

} // namespace cards
