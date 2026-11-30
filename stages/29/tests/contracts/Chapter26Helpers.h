// The helpers for Chapter 26's tests of the bot and the runner's batches, as
// docs/BOT.md says: made-up cards and enemies, Views made by hand, whole
// runs played in the test, and the runner's batch command, run as a person
// runs it.
#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for seeds and hashes
#include <string>    // std::string, for ids, paths and texts
#include <vector>    // std::vector, for hands, lists and lines
#include "bot/Bot.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "rules/RunView.h"
#include "rules/View.h"
#include "Chapter25Helpers.h"

// The helpers for Chapter 26's tests. The bot's rules are tried on Views
// made by hand, with chapter26Catalog()'s made-up cards and enemies, whose
// numbers no tuning of the real data changes. Whole runs are played with
// the real data, in the test, through the run's front, and the batches by
// the runner this build made, which RUNNER_PROGRAM names, in folders made
// with freshFolder(), from Chapter25Helpers.h, in the build folder.

// chapter26Catalog()'s made-up things. The cards, with their costs:
// Jab (0: deal 2 damage), Swing (1: deal 5 damage), Smash (2: deal 12
// damage), Sweep (1: deal 4 damage to every enemy), Toss (0: deal 3 damage
// to a random enemy), Hook (1: apply 6 Bleed), Night Blow (1: deal 9
// damage in the Dark), Ward (1: gain 4 Guard), Wall (2: gain 10 Guard),
// Grit (1: gain 2 Might), Rig (1, Gear: at the start of each turn, gain 1
// Guard), Wick (0: gain 1 Light, then draw a card), Snuff (0: set the Light
// to 0), and their mended forms, Swing+ and Ward+, which only Swing and
// Ward have. The enemies: a rat with 10 health, whose Bite deals 4; an
// ogre with 30, whose Crush deals 7 twice and whose Wait gives it 5 Guard,
// in turn; and a wisp with 5, whose Flicker, a Trick, takes 1 Light. The
// discovery, fork, has three options: lose 6 health and gain 30 silver;
// heal 5; and add a Smash to the deck
rules::Catalog chapter26Catalog();

// An enemy as the View shows it, by id, with this health, its most as its
// definition in chapter26Catalog() has it, this intention and this Guard
rules::EnemyView seen(const std::string& id, int health,
                      const rules::Intention& intention, int guard = 0);

// An attack whose number shows: this much, landing this many times
rules::Intention attack(int amount, int hits = 1);

// A fight's View in the Bright, at the start of turn 1: 40 of 50 health,
// no Guard, 3 Stamina, the Light at 6, these cards in the hand, numbered
// from 0 in order, and these enemies
rules::FightView fightWith(const std::vector<std::string>& hand,
                           const std::vector<rules::EnemyView>& enemies);

// The View with its Light set, and its visibility as the Light makes it
rules::FightView atLight(rules::FightView view, int light);

// The legal Choices of a fight with this View, made from the View and the
// catalog as rules::Fight::allowed() lists them: ending the turn, and then
// each card in the hand that costs no more than the Stamina, with
// NO_TARGET, or if it needs one, at each living enemy from the left
std::vector<rules::Choice> legalIn(const rules::FightView& view,
                                   const rules::Catalog& catalog);

// A run's View in this phase: 40 of 50 health, 100 silver, the lamp at 6,
// at level 3, column 2, and this deck, with nothing offered or for sale
rules::RunView runIn(rules::RunPhase phase,
                     const std::vector<std::string>& deck);

// The cards offered after a fight or at a discovery, and the one taken
struct Reward
{
    std::vector<std::string> offer;   // in order
    std::string taken;                // or "" for none
};

// A run played to its end, or until it's stopped, as a batch plays one
struct Played
{
    rules::RunPhase phase = rules::RunPhase::Map;   // as it ended
    int level = 0;                                  // as it ended
    std::uint64_t hash = 0;                         // as it ended
    rules::Record record;                           // every choice made
    bool stopped = false;   // whether it was stuck, or a fight endless, as
                            // docs/BOT.md says
    std::vector<std::string> gained;   // the cards it gained, in order
    std::vector<Reward> rewards;       // every offer it chose from, in order
};

// The run from this seed the game starts, with the real data, played by
// the bot with these leanings, as docs/BOT.md says a batch plays one
Played playByBot(std::uint32_t seed, const bot::Leanings& leanings = {});

// The same run, played by Choices picked at random from those allowed, with
// rules::Rng(seed)'s range()
Played playAtRandom(std::uint32_t seed);

// The same run, played by always the first Choice allowed
Played playFirst(std::uint32_t seed);

// The runner's batch command with these words after "batch", run as a
// person runs it, with what it says written beside the folder it's given,
// in saidFile, and what it did
Checked runBatch(const std::string& words, const std::string& saidFile);

// The whole of a file, or "" if it isn't there
std::string fileText(const std::string& path);

// Whether there's a file at this path
bool fileThere(const std::string& path);

// A text's lines, without their line breaks
std::vector<std::string> linesOf(const std::string& text);

// A copy of the real data in a folder of this name, made with
// freshFolder(), where the hero starts with 999 health and ten Brace, and
// every encounter is a lone Pale Crawler, so no fight can end but by the
// cold, from Chapter 27's first balance round: the Crawler can't be hurt,
// and its Bites can't get through ten Brace's Guard. Its path "data" in the
// folder
std::string endlessData(const std::string& name);
