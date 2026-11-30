#pragma once
#include <string>    // std::string, for card and enemy ids
#include <vector>    // std::vector, for decks and piles
#include "rules/Catalog.h"
#include "rules/Fight.h"
#include "rules/Map.h"
#include "rules/Run.h"

// The catalog the data files hold. A test fails at once if they have
// problems
rules::Catalog starterCatalog();

// The deck a run starts with, from the data files
std::vector<std::string> starterDeck();

// The starting catalog, plus a dummy with 20 health that never moves
rules::Catalog testCatalog();

// A deck of one card, this many times
std::vector<std::string> copies(const std::string& id, int count);

// A setup with this deck, kept in its order, against these enemies
rules::FightSetup setupWith(const std::vector<std::string>& deck,
                            const std::vector<std::string>& enemies =
                                {"dummy"});

// The first fight of a run: the starting deck, shuffled with seed 42,
// against a Pale Crawler
rules::FightSetup firstFight();

// The ids of the cards in a pile, in order
std::vector<std::string> idsOf(const std::vector<rules::Card>& pile);

// The last event of this kind, or nullptr if there hasn't been one
const rules::Event* lastEvent(const rules::Fight& fight,
                              rules::EventKind kind);

// The tuning a test run starts with: the design's numbers, and the data's
// starting deck
rules::RunTuning runTuning();

// The catalog for test runs. It has the data's cards, enemies and finds,
// and these, made in code. A rat with 1 health and a bite of 1, and a
// biter with 30 health and a bite of 3. Encounters of the rat alone, for
// each kind of fight in each zone, and the boss, instead of the data's.
// Six cards to offer, two of each rarity: jab, kick, hook, elbow, haymaker
// and uppercut, and brace_mended as Brace's mended form. A find,
// warm_stone, that heals 2 as the caver reaches each place. And three
// discoveries instead of the data's. In fork, the options are 30 silver;
// losing 6 health and gaining a jab; or paying 100 silver for a find. In
// cut, both options lose 20 health. And in chooser, they pick a card of 3,
// remove a card, or mend a card
rules::Catalog runCatalog();

// A map of one place on each level, in this order, each leading straight
// down to the next, and then the boss
rules::Map line(const std::vector<rules::PlaceKind>& kinds);

// Wins the run's fight now, the simplest way: it plays Pick Swing at the
// first living enemy whenever it can, and otherwise ends the turn. It
// stops when the fight is over, or after 100 choices
void winFight(rules::Run& run);

// The run's last event of this kind, or nullptr if there hasn't been one
const rules::Event* lastEvent(const rules::Run& run, rules::EventKind kind);

// Plays a fight the simplest way. It plays the first card in the hand that
// it can, on the first living enemy if the card needs one, and when it
// can't play anything, it ends the turn. It stops when the fight is over,
// or after 200 choices
void playSimply(rules::Fight& fight);
