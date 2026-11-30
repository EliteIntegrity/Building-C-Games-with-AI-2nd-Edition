// The front of a run: the Run itself, what it begins with, its state, and
// checking a catalog, writing the expedition log and replaying a run's
// record. What it's waiting for, and the View of what the caver can see,
// are in View.h
#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for the seed and hash
#include <optional>  // std::optional, for a test's own map
#include <string>    // std::string, for ids and the expedition log
#include <vector>    // std::vector, for the deck, finds and offers
#include "Catalog.h"
#include "Choice.h"
#include "Event.h"
#include "Fight.h"
#include "Map.h"
#include "Record.h"
#include "Tuning.h"
#include "View.h"

namespace rules
{

// What a run begins with. A normal run has only its seed and the tuning.
// A test or the dev screen may also give it a map of its own, and finds to
// start with, but then its record replays only with the same setup
struct RunSetup
{
    std::uint32_t seed = 0;
    RunTuning tuning;
    std::optional<Map> map;          // instead of the seed's map
    std::vector<std::string> finds;  // the hero's finds at the start
};

// Everything about a run that can change. The tests read it, and the
// screens read view() instead
struct RunState
{
    Map map;
    int place = -1;              // where the caver is, in the map's list, or
                                 // -1 above the map, before the first place
    RunPhase phase = RunPhase::Path;
    int health = 0;
    int maxHealth = 0;
    int silver = 0;
    int lamp = 0;                // the lamp's level, from 0 to 10
    std::vector<std::string> deck;           // card ids, in the order gained
    std::vector<std::string> finds;          // in the order found
    std::vector<std::string> cardsOffered;   // at a reward or the trader
    std::vector<std::string> findsOffered;   // at the trader
    bool removedHere = false;    // a card was left behind at this trader
    std::string discovery;       // the discovery's id, while at one
    std::vector<std::string> discoveriesSeen;
    bool won = false;
};

// A whole run: the map, the places and their outcomes, silver, rewards,
// and a fight at each fighting place. It's the one door in for the screens
// and the bot, as a fight is within it. As the caver reaches each place,
// the finds' place_entered triggers act, and of their effects only healing
// means anything outside a fight. Each fight's seed is made from the run's
// seed and the fight's place, so the same run always meets the same fights
class Run
{
public:
    // Starts the run above the map: makes the map from the seed, unless
    // the setup gives one, and gives the caver the starting deck, health,
    // silver and lamp. The catalog must outlive the run, and checkRun()
    // must find nothing wrong with it
    Run(const Catalog& catalog, const RunSetup& setup);

    // A temporary catalog would be gone before the run is, so the compiler
    // refuses one
    Run(Catalog&& catalog, const RunSetup& setup) = delete;

    // Whether a choice is allowed now. In a fight, it's the fight's answer
    bool canApply(const Choice& choice) const;

    // The one door in: makes a choice. Returns false, and changes nothing,
    // if the choice isn't allowed
    bool apply(const Choice& choice);

    // Everything that can change. The tests read it; the screens and the
    // bot read view() instead
    const RunState& state() const;

    // Everything the caver can see now, and nothing more
    RunView view() const;

    // The fight now, or nullptr when there's none
    const Fight* fight() const;

    // Everything that's happened outside fights, in order. A fight's own
    // events are in fight()
    const std::vector<Event>& events() const;

    // Every choice the run took, the fights' among them, in order
    const std::vector<Choice>& choices() const;

    // The seed the run started with
    std::uint32_t seed() const;

    // A text dump of the whole run, its fight included, for finding where
    // two computers disagree
    std::string describe() const;

    // A 64-bit hash of describe()'s text
    std::uint64_t hash() const;

    // Whether the last choice can be taken back, or why not. A run allows
    // no take-backs, so every choice in it stands, and this is always
    // InARun, whatever its fight would say on its own
    TakeBack canTakeBack() const;

    // Changes nothing and returns false, since a run allows no take-backs
    bool takeBack();

private:
    // Yours to add to: your implementation may add private members, but
    // the public part above is the contract, and doesn't change
    const Catalog* catalog_ = nullptr;
    RunState state_;

    std::uint32_t seed_ = 0;
    RunTuning tuning_;
    Rng rewards_;       // the Rewards stream: silver, and what's offered
    Rng discoveries_;   // the Discoveries stream: each scene and its chances
    std::optional<Fight> fight_;   // the fight at the place the caver is at
    std::vector<Event> events_;
    std::vector<Choice> choices_;

    // The finds that broke in this run's fights, in the order they broke.
    // None is ever offered again in this run, since each works once a run
    std::vector<std::string> broken_;

    // What can be chosen now, in RunChecks.cpp. The place the caver is at,
    // which there must be
    const Place& here() const;

    // Whether the caver can take the passage to the place at this place in
    // the map's list: one below where they are, or on the top level while
    // they're above the map
    bool canGo(int place) const;

    // Whether the deck has a card at this place
    bool inDeck(int card) const;

    // Whether the card at this place in the deck has a mended form
    bool canMend(int card) const;

    // Whether a card with this id has a mended form in the catalog
    bool mendable(const std::string& id) const;

    // Whether a choice is one the camp takes now: rest, trim the lamp
    // below its most, or mend a card that has a mended form
    bool canCamp(const Choice& choice) const;

    // Whether a choice is one the trader takes now, with the silver to pay
    // for it: buy an offered card or find, leave a card behind once, or
    // leave
    bool canTrade(const Choice& choice) const;

    // Whether the discovery's option at this place can be chosen: its
    // silver can be paid as its outcomes come, whichever finds the dice
    // give, and a card it lets the caver choose is there to choose, so the
    // run never waits for a choice that can't be made
    bool optionOpen(int option) const;

    // The same, for a discovery's option itself
    bool optionOpen(const OptionDef& option) const;

    // The deepest level whose places' kinds the caver can see: SIGHT
    // below where they are, and more for each map_sight perk of a find
    int sight() const;

    // What the trader asks for an offered card, by its rarity
    int cardPrice(const std::string& id) const;

    // Making the choices, in RunPlaces.cpp. Takes the passage to a place:
    // the caver reaches it, the finds' place_entered triggers act, and the
    // place does what its kind does
    void enter(int place);

    // The finds' place_entered triggers act as the caver reaches a place.
    // Only their healing means anything outside a fight
    void wakeFinds();

    // Starts the fight at the place the caver is at, against one of the
    // encounters for its kind of place in its zone, or any boss encounter
    void startFight(PlaceKind kind);

    // Makes a choice in the fight, then moves on if the fight is over
    void playFight(const Choice& choice);

    // Once the fight is over, carries its health and its finds over, then
    // ends the run, or pays the fight's rewards and offers its cards
    void afterFight();

    // Fills the trader's stock: five cards and two finds
    void stockTrader();

    // Picks a discovery the caver hasn't come across in this run, if
    // there's one they can choose an option of
    void comeAcross();

    // Takes an offered card, or none, and goes back to the map
    void takeReward(const Choice& choice);

    // Rests, trims the lamp or mends a card, and goes back to the map
    void atCamp(const Choice& choice);

    // Buys, leaves a card behind, or leaves the trader
    void atTrader(const Choice& choice);

    // Carries out the outcomes of the discovery's option at this place,
    // in order, waiting for the caver if one asks for a choice
    void chooseOption(int option);

    // The caver is back on the map, choosing where to go next
    void backToPath();

    // The outcomes, in RunOutcomes.cpp. Gives back health, up to full
    void heal(int amount);

    // Takes health, which ends the run at 0
    void loseHealth(int amount);

    // Adds to the silver, or takes from it if the change is below 0
    void changeSilver(int change);

    // Puts a card in the deck, if the catalog has it
    void gainCard(const std::string& id);

    // Gives the hero a find, if the catalog has it
    void gainFind(const std::string& id);

    // Gives the hero a find they haven't got, picked by chance from those
    // findsToOffer() would offer, or the cache's silver once there's none
    void gainNewFind(Rng& rng);

    // Gives the hero the find a discovery names, or the cache's silver
    // instead if they've had it in this run, as a find by chance gives it
    // once there's none left
    void gainNamedFind(const std::string& id);

    // Whether the hero has had this find in this run: it's among these,
    // the finds they have, or it broke. One they've had is never given
    // again
    bool hadFind(const std::string& id,
                 const std::vector<std::string>& finds) const;

    // Raises the lamp's level by 1, up to 10
    void trimLamp();

    // Leaves the card at this place in the deck behind
    void removeCard(int card);

    // Turns the card at this place in the deck into its mended form
    void mendCard(int card);

    // Ends the run, won or lost
    void endRun(bool won);

    // This many cards to offer, each picked by chance by the rarity odds,
    // with no card twice. Starting cards and mended forms are never offered
    std::vector<std::string> cardsToOffer(int count, Rng& rng) const;

    // This many finds the hero hasn't got, and that haven't broken in this
    // run, picked by chance, with no find twice, or as many as there are
    std::vector<std::string> findsToOffer(int count, Rng& rng) const;
};

// Empty if the catalog can make a run: a fight and a hard fight in each
// zone, a boss, and a starting deck of cards it has. Otherwise, what's
// missing
std::string checkRun(const Catalog& catalog, const RunTuning& tuning);

// The expedition log's text, for the end of a run: the seed, how far the
// caver got, and the deck and finds they had
std::string expeditionLog(const Catalog& catalog, const Run& run);

// Makes each of a run's record's choices, in order. Returns false if the
// record isn't a run's, comes from another version of the rules or a
// different seed, or if one of its choices is refused
bool replay(Run& run, const Record& record);

}
