// The helpers for the book's tests: those in tests/contracts, and the
// book's own that they lack.
#pragma once
#include <cstdint>   // std::uint32_t, for a fight's and a run's seed
#include <string>    // std::string, for card and chance ids
#include <vector>    // std::vector, for a deck
#include "../contracts/TestHelpers.h"
#include "rules/Catalog.h"
#include "rules/Enemy.h"
#include "rules/Fight.h"
#include "rules/Find.h"
#include "rules/Map.h"
#include "rules/Run.h"
#include "rules/Tuning.h"

// The book's tests use the helpers in tests/contracts, which this includes,
// and the helpers of the book's they lack, which are here

// A setup with this deck against one dummy, as the book's setupWith() gives
// when it's given no enemies
rules::FightSetup setupWith(const std::vector<std::string>& deck);

// Our first fight, as firstFight() makes it, but from this seed. The book's
// firstFight() is the same fight from seed 42, where ours uses
// FIRST_FIGHT_SEED
rules::FightSetup firstFight(std::uint32_t seed);

// The enemy's chance with this id, or nullptr if it has none. The book's
// rules have this function, beside findMove(), and its Chapter 12 tests use
// it. Ours finds a move with EnemyDef::findMove(), and has no function in
// the rules that finds a chance
const rules::ChanceDef* findChance(const rules::EnemyDef& enemy,
                                   const std::string& id);

// From Chapter 25, a hash as ours writes it: 16 hexadecimal digits, in
// lower case, as the runner prints a fight's hash and the game's log a
// run's. The book's tests write a hash in decimal, with std::to_string()
std::string hexHash(std::uint64_t hash);

// From Chapter 16, the book's helpers for its tests of a run, and the
// helpers that put the book's front of a run into our words. Ours says
// what the hero brings in the RunSetup, where the book's says it in its
// RunTuning; our path names a column on the next level, where the book's
// names a place in the map's list; and our map always has every level, so
// a test's short map is the last levels above the boss

// The tuning a test run starts with, as the book's runTuning() gives it:
// our RunTuning, with the book's own numbers wherever both have a number
// the design leaves to the tuning, its prices, starting silver, rarities and
// place weights among them, so a test of what the tuning says is asked with
// the tuning it was written for. The design's numbers are the same in both
rules::RunTuning runTuning();

// The setup of a run from this seed, as the book's Run makes one from a
// setup with only its seed and runTuning(): the map makeMap() makes from the
// seed, the starting deck, 50 health of 50, and the tuning's lamp and
// starting silver, above the map, with no finds
rules::RunSetup runSetup(const rules::Catalog& catalog, std::uint32_t seed);

// The setup of a run from this seed on a test's own map, as the book's
// onMap() gives it, but in our words: as runSetup() gives it, but on
// this map. On a map line() makes, the hero starts at the foot of its
// passage down, just above the line's own places, so the next Path goes to
// the first of them; on any other, above the map
rules::RunSetup setupOn(const rules::Map& map, std::uint32_t seed);

// The column line() puts its own places in, which the boss is in too, so
// Choice::path(LINE_COLUMN) goes down the line to its next place
constexpr int LINE_COLUMN = rules::BOSS_COLUMN;

// The book's line(): a place of each of these kinds, in this order, each
// leading straight down to the next, and the last to the boss. Our map
// has a place on every level, so the line's places are the last levels
// above the boss, in LINE_COLUMN, below a passage of camps down the column
// beside it, which setupOn() starts the hero at the foot of. Each fight's,
// hard fight's and the boss's encounter is the one runCatalog() has for its
// kind in its zone
rules::Map line(const std::vector<rules::PlaceKind>& kinds);

// The encounter runCatalog() has for a place of this kind on this level:
// one of its rat fights for a fight or a hard fight, by the level's zone,
// and its boss for the boss, or none for any other kind
std::string ratEncounter(rules::PlaceKind kind, int level);

// The catalog for test runs, as the book's runCatalog() makes it: the
// data's cards, enemies and finds, the dummy, and these, made in code. A rat
// with 1 health and a bite of 1, and a biter with 30 health and a bite of 3.
// Encounters of the rat alone, for each kind of fight in each zone, and the
// boss, instead of the data's. Six cards to offer, two of each rarity: jab,
// kick, hook, elbow, haymaker and uppercut, and brace_mended as Brace's
// mended form. A find, warm_stone, that heals 2 as the caver reaches each
// place. And three discoveries instead of the data's. In fork, the options
// are 30 silver; losing 6 health and gaining a jab; or paying 100 silver
// for a find. In cut, both options lose 20 health. And in chooser, they pick
// a card of 3, leave a card behind, or mend a card
rules::Catalog runCatalog();

// Wins the run's fight now, the simplest way, as the book's winFight() does:
// it plays Pick Swing at the first living enemy whenever it can, and
// otherwise ends the turn. It stops when the fight is over, or after 100
// choices
void winFight(rules::Run& run);

// The run's last event of this kind, or nullptr if there hasn't been one
const rules::Event* lastEvent(const rules::Run& run, rules::EventKind kind);

// The ids of these finds that aren't broken, in order. The book's run and
// fight keep only these, since a find that breaks leaves its finds, where
// ours keeps it, marked broken
std::vector<std::string> findsHeld(const std::vector<rules::Find>& finds);

// Whether the run is over, won or lost, as the book's RunPhase::Over is
bool over(const rules::RunState& state);

// Whether the run is won, as the book's RunState::won is
bool won(const rules::RunState& state);

// The ids of the wares a trader still has, in order, as the book's
// cardsOffered and findsOffered list them: what's bought is taken off the
// book's offer, where ours marks it sold
std::vector<std::string> offered(const std::vector<rules::Ware>& wares);

// The prices of the wares a trader still has, in order, as the book's
// cardPrices and findPrices list them
std::vector<int> prices(const std::vector<rules::Ware>& wares);

// What leaving a card behind costs now, as the book's removePrice says it:
// the trader's price, or 0 once a card has been left behind on this visit,
// which ours says with Stock::left
int removePrice(const rules::Stock& stock);

// Which of the discovery's options the hero can take now, as the book's
// RunView::optionsOpen says: each one the run allows, with some card or
// none. Our View doesn't say, so this asks the run
std::vector<bool> optionsOpen(const rules::Catalog& catalog,
                              const rules::Run& run);

// The expedition log's text, as the book's expeditionLog() gives it: ours
// is the run's end screen's, as lines, which this puts together, a line
// each
std::string expeditionLog(const rules::Catalog& catalog,
                          const rules::Run& run);

// The places, by their place in the map's list, that this place's passages
// lead to, from left to right, as the book's Place::below lists them, or -1
// for one the map has no place for. Our Place::next lists the columns
// they lead to on the next level instead
std::vector<int> below(const rules::Map& map, const rules::Place& place);
