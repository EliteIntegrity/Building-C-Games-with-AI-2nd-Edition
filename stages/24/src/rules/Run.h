// The front of a run, from Chapter 16: the choices it allows, and its
// events, View and record, from the top of the cave to the boss.
#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for the seed, the
                     // fingerprint and the hash
#include <optional>  // std::optional, for the fight and what the lamp hides
#include <string>    // std::string, for ids and describe()
#include <vector>    // std::vector, for the deck, the map and the events
#include "Catalog.h"
#include "Choice.h"
#include "Event.h"
#include "Fight.h"
#include "Find.h"
#include "Map.h"
#include "Record.h"
#include "Rng.h"
#include "Tuning.h"

namespace rules
{

// From Chapter 16: a whole run, from the top of the cave to the boss, or a
// fall. It's a second front beside the fight's, built the same way: it
// allows choices, makes them, and gives its events, its View and its record,
// so a test or the runner can play a whole run with no window.

// Where a run is: what the hero is doing, and so which choices it allows,
// and which screen shows it
enum class RunPhase
{
    Map,         // choosing a place to go down to
    Fight,       // in a fight, whose choices the run allows and makes
    Reward,      // choosing one of the cards offered, or none
    Camp,        // choosing to rest, mend a card or trim the lamp
    Trader,      // buying, leaving a card behind, or moving on
    Discovery,   // choosing one of the discovery's options
    Won,         // the boss is beaten, and the run is over
    Lost,        // the hero's health reached 0, and the run is over
};

// One thing a trader sells: a card or a find, by id, its price in silver,
// and whether the hero has bought it, since each is sold once
struct Ware
{
    std::string id;
    int price = 0;
    bool sold = false;

    bool operator==(const Ware&) const = default;
};

// A trader's wares, as the hero finds them, and what has gone since
struct Stock
{
    std::vector<Ware> cards;   // in the order they were laid out
    std::vector<Ware> finds;   // in the order they were laid out
    int leavePrice = 0;        // what leaving a card behind costs
    bool left = false;         // whether a card has been left behind on
                               // this visit, which it can be once

    bool operator==(const Stock&) const = default;
};

// What the player can see of a place on the map: where it is, where it
// leads, and its kind, where the lamplight shows it. Its encounter never
// shows
struct PlaceView
{
    int level = 0;
    int column = 0;
    std::optional<PlaceKind> kind;   // empty beyond the lamplight
    std::vector<int> next;           // as the Place's

    bool operator==(const PlaceView&) const = default;
};

// How a run begins: its seed and its map, what the hero brings, and the
// run's numbers. newRun() makes the one the game starts, and a test may make
// its own, which checkRunSetup() must pass
struct RunSetup
{
    // Where the run's random numbers come from: the map's, and through
    // placeSeed(), every place's. The same setup and the same choices make
    // the same run, on every computer
    std::uint32_t seed = 0;

    // The fingerprint of the data the run is played with, as content hands
    // it over, which the run's record keeps
    std::uint64_t fingerprint = 0;

    RunTuning tuning;   // the run's numbers
    Map map;            // makeMap()'s, from the seed, or a test's own

    // Card ids, in the order each of the run's fights starts its deck from
    std::vector<std::string> deck;

    int health = 50;
    int maxHealth = 50;
    int lamp = 6;       // the lamp's level, from 0 to MAX_LIGHT
    int silver = 0;

    // The ids of the hero's finds, in the order they act, none of them
    // broken. The same find may be there more than once
    std::vector<std::string> finds;

    // Where the hero starts: at level 0, above the map, as a run starts, or
    // at a place on it, as a test may set, as if just done with it
    int level = 0;
    int column = 0;

    // Whether the run's fights shuffle, as a FightSetup's shuffleDeck says.
    // Tests turn it off to keep the deck's order
    bool shuffleDeck = true;
};

// Everything about a run as it is now. Tests may read all of it, but the
// screen and the bot see only the RunView. The fight it's in is fight(),
// which has a state of its own
struct RunState
{
    RunPhase phase = RunPhase::Map;

    // The hero's health and most health. During a fight, the health is as
    // it was as the fight began, and as the fight ends, it's the fight's
    int health = 0;
    int maxHealth = 0;

    int silver = 0;
    int lamp = 0;   // the lamp's level: the Light each fight starts at

    std::vector<std::string> deck;   // card ids, in order
    std::vector<Find> finds;         // in the order the hero gained them,
                                     // each noting whether it's broken

    Map map;

    // Where the hero is: the level and column of the place the hero went
    // down to last, or the setup's place, or level 0, above the map
    int level = 0;
    int column = 0;

    // In the Reward phase, the ids of the cards offered, in order, and
    // empty otherwise
    std::vector<std::string> offer;

    // In the Trader phase, its wares, and Stock{} otherwise
    Stock stock;

    // In the Discovery phase, the discovery's id, and empty otherwise
    std::string discovery;

    // The ids of the discoveries the run has come upon, in the order it
    // came upon them
    std::vector<std::string> discoveries;

    // The setup's seed, and in the Discovery phase, the place's discoveries
    // stream, which picked the discovery and which its option's outcomes
    // draw from. Rng{0} in every other phase
    std::uint32_t seed = 0;
    Rng stream{0};

    // The whole run as text, for tests. States that differ in anything are
    // described differently, which for the stream means in how many numbers
    // it has used, as Rng::used() says. The layout is the code's to choose
    std::string describe() const;
};

// What the player can see of a run: all of it but where its places' kinds
// are beyond the lamplight, and the encounters. The screen and the bot see a
// run only through this, and its fight through the fight's own View
struct RunView
{
    RunPhase phase = RunPhase::Map;
    int health = 0;                  // as RunState's
    int maxHealth = 0;
    int silver = 0;
    int lamp = 0;
    std::vector<std::string> deck;   // in order
    std::vector<Find> finds;         // in order, the broken too
    int level = 0;                   // where the hero is, as RunState's
    int column = 0;

    // How many levels below the hero's the lamplight shows the kinds of the
    // places on: the tuning's mapSight, and the amount of every MapSight
    // perk of the hero's finds that aren't broken
    int sight = 0;

    // Every place on the map, in the Map's order, with its kind where it
    // shows: on every level down to the hero's level and sight added up,
    // and on the boss's, which always shows. So at level 0, with no find,
    // the kinds on levels 1 to 3 show, and the deeper ones don't
    std::vector<PlaceView> map;

    std::vector<std::string> offer;   // as RunState's
    Stock stock;                      // as RunState's
    std::string discovery;            // as RunState's

    bool operator==(const RunView&) const = default;
};

// One run. Each choice is carried out whole, and each step adds the events
// that say what it changed. A run's events are its own and its fights', all
// in the order they came, and its choices are its own and its fights'.
//
// The run starts with RunStarted, in the Map phase, where the setup says,
// with its health and most health, silver, lamp, deck and finds. Nothing
// happens at the place it starts at.
//
// In the Map phase, Path goes down to the place in its column on the next
// level, which the hero's place must lead to, or from level 0, any place on
// level 1, with Moved. What's there happens then:
// - At a Fight, a HardFight or the Boss, the run's fight starts, and it's
//   the Fight phase.
// - At a Camp, it's the Camp phase.
// - At a Trader, its wares are laid out, as below, and it's the Trader
//   phase.
// - At a Cache, the hero gains a find at random, as GainFind does, from the
//   place's rewards stream, or once the hero has every find there is, 50
//   silver, as GainSilver gives it, and it's the Map phase again.
// - At a Discovery, one is picked, with the place's discoveries stream's
//   range(), from the catalog's discoveries the run hasn't come upon, in
//   the catalog's order, or once it has come upon every one, from all of
//   them. Then Discovered, and it's the Discovery phase.
// A place's rewards stream is Rng(streamSeed(placeSeed(seed, level,
// column), Stream::Rewards)), and its discoveries stream the same with
// Stream::Discoveries, each made as the hero arrives. As the hero arrives,
// after Moved and before what's there happens, the PlaceEntered moment
// comes: each of the hero's finds that isn't broken, in order, acts as it
// would at a fight's moment, with FindWoke, about its place in the hero's
// finds, just before the first of its trigger's effects whose condition
// holds, at the lamp's level. With no fight, only a Heal at the hero lands,
// and it heals as the Heal outcome does. The other effects do nothing.
//
// The run's fight is an ordinary fight, made from the run: against its
// place's encounter's enemies, from left to right, with the run's deck in
// its order, the hero's health and most health, the lamp's level as its
// Light, and the ids of the hero's finds that aren't broken, in order. Its
// seed is placeSeed(seed, level, column), and it shuffles unless the
// setup's shuffleDeck is false. Its takeBacks is false, so every play in a
// run stands: the run has no take-back, and through fight(), which is all
// the screens see of it, the fight's canTakeBack() is false and its
// takeBackRefusal() is NotAllowed, from its start. In the Fight phase, the
// run allows the choices its fight allows, the dev screen's commands among
// them, and makes them in it, and its events become the run's as they come.
// As the fight ends, which it can as it starts, the hero's health is the
// fight's, and a find that broke in it is broken in the run. The run's deck
// is as it was: a card a fight adds, or uses up, is gone with it, as its
// Light is.
// - A fight that's lost ends the run, with RunLost, as the health is 0.
// - The boss's fight, won, ends it, with RunWon.
// - A Fight or a HardFight, won, has rewards, from the place's rewards
//   stream: the tuning's fightSilver, or hardFightSilver for a HardFight,
//   as GainSilver gives it; for a HardFight, a find at random, as GainFind
//   gives one; and an offer of rewardCards cards, as PickCard makes one.
//
// Each outcome, as Outcome.h lists them, has its events:
// - Heal: HealthChanged, by what it heals, never above the most health.
// - LoseHealth: HealthChanged, by what it takes, never below 0. At 0,
//   RunLost ends the run, and nothing more is carried out.
// - GainSilver and PaySilver: SilverChanged.
// - GainFind: FindGained, for the find it names, or with none, for one
//   picked with the stream's range() from the catalog's finds the hero
//   hasn't got, broken or not, in the catalog's order. With none left, it
//   draws no number.
// - AddCard: CardGained, as the card joins the end of the deck.
// - PickCard: an offer, as below, with CardsOffered, unless it holds none.
//   The hero takes from it in the Reward phase, once all else that's
//   happening there is done.
// - LeaveCard: CardLeftBehind, as the card leaves the deck, and the cards
//   after it move up a place.
// - MendCard: CardMended, as the card becomes its mended form, in its
//   place.
// - TrimLamp: LampChanged, by what it raises the lamp's level, never above
//   MAX_LIGHT.
// An outcome that changes nothing makes no event, as an amount of 0 or a
// heal at full health doesn't.
//
// An offer picks up to its amount of different cards, one at a time, from
// the catalog's common, uncommon and rare cards, never a starter or a
// mended one: first a rarity, with the stream's pick() and the tuning's
// rarity weights, in the order common, uncommon, rare, from the rarities
// whose weight is above 0 and that have a card not offered yet; then a
// card of that rarity, with the stream's range(), from those not offered
// yet, in the catalog's order. When no rarity is left, the offer stops,
// and draws no more, so it may hold fewer, or none. In the Reward phase,
// TakeCard adds the card at its place in the offer to the end of the deck,
// with CardGained, and SkipCards takes none. Either way, the offer is gone,
// and it's the Map phase.
//
// In the Camp phase, Rest heals the tuning's restHeal, as Heal does; Mend
// mends the card at its place in the deck, as MendCard does, if it has a
// mended form, its definition's mended; and Trim raises the lamp's level by
// the tuning's trim, as TrimLamp does, but only below MAX_LIGHT, so no camp
// is wasted on a trim that raises nothing. Then it's the Map phase.
//
// A trader lays out its wares, from the place's rewards stream: first an
// offer of the tuning's traderCards cards, each at the tuning's price for
// its rarity, commonPrice, uncommonPrice or rarePrice; then up to
// traderFinds finds, each picked as GainFind picks one at random, but from
// those not laid out already, each at the findPrice; and leaving a card
// behind at the leavePrice. In the Trader phase, BuyCard buys a card that
// isn't sold, if the hero has its price: the hero pays it, as PaySilver
// does, gains the card, as AddCard does, and it's sold. BuyFind buys a find
// in the same way, gaining it as GainFind does. LeaveCard, if the hero has
// the leavePrice, pays it, as PaySilver does, and leaves the card at its
// place in the deck behind, as LeaveCard does, once a visit, while the deck
// has more than one card. Each leaves the run in the Trader phase, and
// MoveOn leads to the Map phase, and the wares are gone.
//
// In the Discovery phase, Option takes one of its options, if the hero has
// the silver its PaySilver outcomes add up to, and with a card that suits
// it: for an option with a LeaveCard outcome, the place of a card in the
// deck, while the deck has more than one; with a MendCard outcome, the
// place of a card with a mended form; and with neither, NO_CARD. Its
// outcomes are carried out in order, with the place's discoveries stream,
// the card's place counted in the deck as it was when the option was
// taken. Then, unless the run is over, it's the Reward phase if cards are
// offered, and the Map phase if not, and the discovery is gone. An option
// has no more than one LeaveCard or MendCard outcome, and no more than one
// PickCard outcome, as content makes sure.
//
// No choice is allowed once the run is won or lost, and none that isn't
// its phase's, such as Path in a fight or Play at a camp.
class Run
{
public:
    // Starts the run. The catalog must outlive the run, and the setup must
    // be one that checkRunSetup() passes
    Run(const Catalog& catalog, const RunSetup& setup);

    // A temporary catalog would be gone before the run is, so the compiler
    // refuses one
    Run(Catalog&& catalog, const RunSetup& setup) = delete;

    // Whether a choice is allowed now, as above
    bool canApply(const Choice& choice) const;

    // The one door in: makes a choice, in the run or in its fight. Returns
    // false, and changes nothing, if the choice isn't allowed
    bool apply(const Choice& choice);

    // Everything about the run as it is now
    const RunState& state() const;

    // What the player can see now, as RunView says
    RunView view() const;

    // The fight the run is in, or once it's over, the last one it was in,
    // or nullptr before its first. A screen shows it as it shows any fight,
    // but can take nothing back in it, as above
    const Fight* fight() const;

    // Everything that's happened, in order: the run's own events and its
    // fights'
    const std::vector<Event>& events() const;

    // Every choice that was allowed, in order, its fights' among them
    const std::vector<Choice>& choices() const;

    // The setup's seed, which the run's record keeps
    std::uint32_t seed() const;

    // The run's record: a run's, of this version of the rules, with the
    // setup's seed and fingerprint, and every choice the run allowed, which
    // the game saves after every choice
    Record record() const;

    // The FNV-1a hash, from Hash.h, of the whole run as text: its state, as
    // describe() gives it, its fight's, if it has one, and every event, in
    // order, as a fight's hash() takes them, with the id of each of the
    // run's own events. The same setup and the same choices give the same
    // hash on every computer and in every build, so a replay proves it
    // reached the same end by matching it, and runs that differ in anything
    // hash differently
    std::uint64_t hash() const;

private:
    // Yours to add to: your implementation may add private members, but
    // the public part above is the contract, and doesn't change
    const Catalog* catalog_ = nullptr;
    RunSetup setup_;
    RunState state_;
    std::optional<Fight> fight_;
    std::vector<Event> events_;
    std::vector<Choice> choices_;
};

// Empty if the setup is one a run can start from: its deck and its finds
// name only cards and finds the catalog has; its most health is at least 1,
// and its health from 1 to that; its lamp is from 0 to MAX_LIGHT, and its
// silver at least 0; its map is laid out as Map says, each place's next
// leading to places on the next level, in its own column or one beside it,
// but on the last level, which leads to the boss; each Fight's, HardFight's
// and the boss's encounter is one the catalog has, of the place's kind, and
// names only enemies it has, no more than MOST_ENEMIES; the catalog has a
// discovery, if the map has a Discovery; and it starts at level 0, or at a
// place on its map other than the boss. Otherwise, what's wrong
std::string checkRunSetup(const Catalog& catalog, const RunSetup& setup);

// The setup of a run as the game starts one, from this seed: the starting
// deck, in its order; this health, as the hero's health and most health;
// the tuning's lamp and startingSilver; no finds; the map makeMap() makes
// from the seed, with the tuning's place weights; at level 0; shuffling;
// and with the tuning and this fingerprint of the data. content hands over
// each of them: the catalog, the tuning, its starting deck and health, and
// the fingerprint
RunSetup newRun(const Catalog& catalog, const RunTuning& tuning,
                const std::vector<std::string>& startingDeck, int health,
                std::uint32_t seed, std::uint64_t fingerprint);

// Makes a run's record's choices, in order, in a run just started from a
// setup with the record's seed and fingerprint. Returns false, and changes
// nothing, if the record isn't a run's, is from another version of the
// rules, or has another seed or another fingerprint, or if the run has made
// a choice already. Otherwise it makes the choices until the run refuses
// one, and returns whether it allowed them all. So a save from an older
// version of the rules, or of the data, says so, and the game starts a new
// run instead
bool replay(Run& run, const Record& record);

}
