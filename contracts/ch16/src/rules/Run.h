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

// What the run is waiting for, which decides the choices it takes
enum class RunPhase
{
    Path,        // a passage to take: path
    Fight,       // the fight's choices, as a fight takes them
    Reward,      // a card to pick from those offered, or none: pick, skip
    Camp,        // rest, mend a card, or trim the lamp: rest, mend, trim
    Trader,      // buy card, buy find, remove, or leave
    Discovery,   // one of the scene's options: pick
    Remove,      // the card to leave behind: remove
    Mend,        // the card to mend: mend
    Over,        // the run is won or lost, and takes nothing more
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

// What the caver can see of a run: everything in RunState, but the map
// shows each place's kind only as far as the lamplight reaches, and
// deeper places as Unknown. The trader's prices and the discovery's
// options are worked out here, so no screen has to
struct RunView
{
    Map map;                     // deeper than sight, every kind is Unknown
    int sight = 0;               // the deepest level whose kinds show
    int place = -1;
    RunPhase phase = RunPhase::Path;
    int health = 0;
    int maxHealth = 0;
    int silver = 0;
    int lamp = 0;
    std::vector<std::string> deck;
    std::vector<std::string> finds;
    std::vector<std::string> cardsOffered;
    std::vector<int> cardPrices;   // at the trader, one for each card
    std::vector<std::string> findsOffered;
    std::vector<int> findPrices;   // at the trader, one for each find
    int removePrice = 0;           // at the trader, until a card is removed
    std::string discovery;
    std::vector<bool> optionsOpen;   // which of the discovery's options the
                                     // caver can choose, with their silver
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

    // In a fight, whether its last choice can be taken back, or why not.
    // Outside a fight, NothingThisTurn, since nothing else can be
    TakeBack canTakeBack() const;

    // Takes back the fight's last choice, as the fight would, and returns
    // true. Returns false, and changes nothing, if it can't be
    bool takeBack();

private:
    // Yours to add to: your implementation may add private members, but
    // the public part above is the contract, and doesn't change
    const Catalog* catalog_ = nullptr;
    RunState state_;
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
