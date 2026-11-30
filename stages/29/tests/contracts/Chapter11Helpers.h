// The helpers for Chapter 11's tests of statuses, Gear and finds: the
// made-up things in their catalog, and events as text.
#pragma once
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for decks, events and finds
#include "doctest/doctest.h"
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "rules/Status.h"
#include "TestHelpers.h"

// The helpers for Chapter 11's tests.
//
// chapter11Catalog(), in Chapter11Catalog.cpp, is testCatalog(), which holds
// the real data, its eight finds and the frenzied Drip Bats among it, with
// these made up besides. A card costs 0 unless it says otherwise.
//
// Cards like the design's own: Chisel Strike (1: deal 3 damage and apply 3
// Bleed); Blind Swing (1: deal 5 damage, or 12 in the Dark); Lamp Oil (1:
// gain 3 Light, used up); Flare (1: set the Light to 10, and every enemy
// gains 1 Exposed, used up); Chalk the Wall (gain 2 Guard, kept); Douse (set
// the Light to 0, and gain 2 Stamina); Belay Rig (Gear, 2: at the start of
// each of your turns, gain 3 Guard); and Night Eyes (Gear, 2: perks
// IgnoreDarkDamage and DarkHitsHarder 2).
//
// Cards that give statuses: War Cry (gain 2 Might); Stance (gain 2
// Footing); Rattle (2 Shaken to the chosen enemy); Expose (2 Exposed to the
// chosen enemy); Tremble (gain 1 Shaken); Lower Guard (gain 1 Exposed);
// Open Vein (gain 3 Bleed); Open Wound (4 Bleed to the chosen enemy); Bad
// Omen (gain 5 Bleed, 2 Shaken and 2 Exposed); and Curse All (every enemy
// gains 3 Bleed, 2 Shaken and 2 Exposed).
//
// Other cards: Poke (deal 1 damage); Tap (deal 0 damage); Crouch (gain 0
// Guard); Layered Guard (gain 2 Guard twice); Bandage (heal 5); Mend Foe
// (the chosen enemy heals 4); Rock (deal 2 damage, used up); Gather Rocks
// (add 2 Rocks to your hand); Scatter Rocks (add a Rock to your discard
// pile); Muck (1: does nothing); Gust (lose 3 Light); Keepsake (gain 1
// Light, kept and used up); Lamp Test (gain 1 Guard; 2 more in the Dark; 4
// more when not; 8 more with at least 5 Light; 16 more with at most 3; and
// 32 more at exactly 3); Dark Lunge (set the Light to 0, then deal 9 damage
// in the Dark); Dark Flurry (in the Dark, deal 4 damage twice); Dark Throw
// (in the Dark, deal 3 damage to a random enemy); Finishing Blow (deal 5
// damage, then heal 3); Blood Oath (deal 10 damage to yourself, used up);
// Tally (Gear: whenever you play a card, gain 1 Guard); Ember Trap (Gear:
// at the end of each of your turns, deal 2 damage to every enemy); Pitons
// (Gear, 1: gain 2 Guard, and at the start of each of your turns, gain 2
// Guard); and Lantern Lens (Gear: perk SeeIntentionsInDim).
//
// The enemies, with their health: Spider (8: Bite, 2 damage and 3 Bleed to
// the hero, then Skitter, which does nothing, in turn); Shaker (30: Rattle,
// 4 damage and 1 Shaken to the hero); Marker (30: Mark, 1 Exposed to the
// hero); Rager (30: Slam, 5 damage; at FightStart it gains 3 Might); Warden
// (30: Wall, 6 Guard for itself; at FightStart it gains 2 Footing); Eel (30:
// Lunge, 4 damage when not in the Dark, and 9 in the Dark); Burster (30:
// Burst, 4 damage to every enemy, then 4 to the hero); Slime (30: Ooze,
// adds a Muck to your discard pile); Leech (20: Drain, 3 damage, then it
// heals 3); Glowworm (12: Nibble, 1 damage; whenever it's hurt, the Light
// goes up 1); and these, which never move: Stoker (30: whenever you play a
// card, it gains 1 Might); Turtle (30: at TurnStart it gains 3 Guard);
// Lurker (30: at TurnEnd the Light goes down 1); Wisp (2: at TurnEnd the
// Light goes down 1); Hexer (30: at TurnEnd the hero gains 1 Exposed); and
// Mourner (5: whenever another enemy dies, the Light goes down 1).
//
// The finds, besides the real eight: Tin of Tea (at TurnStart, gain 1
// Stamina); Echo Shell (whenever you play a card, gain 1 Light); Scar Charm
// (whenever you're hurt, gain 2 Guard); Trophy Tooth (whenever an enemy
// dies, heal 2); Up Charm (whenever the Light changes, gain 1 Light); Down
// Charm (whenever the Light changes, lose 1 Light); Flicker Charm (whenever
// the Light changes, gain 1 Guard); Watch Fire (at TurnEnd, gain 3 Guard);
// Blasting Cap (at FightStart, deal 3 damage to every enemy); Hobnail Boots
// (at FightStart, gain 2 Footing); Dark Charm (perk DarkHitsHarder 1);
// Waystone (at PlaceEntered, heal 3); and Cursed Coin (at FightEnd, deal 5
// damage to yourself)
rules::Catalog chapter11Catalog();

// A setup with this deck, against these enemies, with these finds, with the
// usual health and Light, keeping the deck's order, as setupWith() does
rules::FightSetup setupWithFinds(const std::vector<std::string>& deck,
                                 const std::vector<std::string>& enemies,
                                 const std::vector<std::string>& finds);

// The events of this kind, in order
std::vector<rules::Event> eventsOf(const std::vector<rules::Event>& events,
                                   rules::EventKind kind);

// Who each event of this kind is about, in order
std::vector<int> whosOf(const std::vector<rules::Event>& events,
                        rules::EventKind kind);

// One StatusChanged event's who, status and change
struct StatusChange
{
    int who = rules::HERO;
    rules::Status status = rules::Status::Might;
    int amount = 0;

    bool operator==(const StatusChange&) const = default;
};

// The StatusChanged events among these, in order
std::vector<StatusChange> statusChanges(
    const std::vector<rules::Event>& events);

// An event as short text, so a check's failure is easy to read: its kind,
// then "@" and the enemy it's about, if it's about one, and then what it
// carries. As in "Damaged @0 5", "Damaged 2 blocked 4" for the hero,
// "StatusChanged @1 shaken -1", "Drew brace#3", "Played @0 pick_swing#2",
// "CardAdded rock#6 hand", "FindWoke 0", from Chapter 12, "Arrived @1 6"
// for an enemy that arrives at place 1 with 6 health, and from Chapter 14,
// "HealthSet 20" for the hero's health set to 20
std::string eventText(const rules::Event& event);

// The events as eventText() writes them, in order: all of them, or only
// those of these kinds
std::vector<std::string> eventTexts(
    const std::vector<rules::Event>& events,
    const std::vector<rules::EventKind>& only = {});

namespace doctest
{

// Shows a status change in a failed check, as in {-1 bleed -2}
template <>
struct StringMaker<StatusChange>
{
    // The change as text
    static String convert(const StatusChange& change);
};

// Shows someone's statuses in a failed check, as in {might 2, bleed 3}, or
// {} for none
template <>
struct StringMaker<rules::StatusPoints>
{
    // The points as text
    static String convert(const rules::StatusPoints& points);
};

}
