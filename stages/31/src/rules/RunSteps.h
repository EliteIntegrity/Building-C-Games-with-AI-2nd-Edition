// The rules a run's choices follow, from Chapter 16: which choices it allows,
// RunAllows, and the steps that make them, RunSteps.
#pragma once
#include <cstddef>   // std::size_t, for places in the events and finds
#include <cstdint>   // std::uint32_t, for seeds
#include <optional>  // std::optional, for the run's fight
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for the events and offers
#include "Run.h"

namespace rules
{

// The silver a cache gives once the hero has every find there is, so no
// cache is ever empty, as Run.h says
constexpr int CACHE_SILVER = 50;

// From Chapter 16, which choices a run allows now, as Run.h says, from the
// run's state and its fight, which it's handed and never changes. Its code
// is in RunAllows.cpp
class RunAllows
{
public:
    // The rules for a run with this catalog, in this state, with this
    // fight
    RunAllows(const Catalog& catalog, const RunState& state,
              const std::optional<Fight>& fight);

    // Whether the run allows the choice now
    bool allows(const Choice& choice) const;

private:
    const Catalog& catalog_;
    const RunState& state_;
    const std::optional<Fight>& fight_;

    // Whether the run allows each phase's own choices now
    bool pathAllowed(const Choice& choice) const;
    bool campAllowed(const Choice& choice) const;
    bool traderAllowed(const Choice& choice) const;
    bool optionAllowed(const Choice& choice) const;

    // Whether the card at this place in the deck has a mended form
    bool mendable(int card) const;

    // From Chapter 31: whether the card at this place in the offer can be
    // packed: it's marked Used up, and the pack has room
    bool packable(int place) const;
};

// From Chapter 16, the steps a run's choices are made of, as Run.h says,
// which Run's apply() hands on to, once RunAllows has allowed the choice.
// It works on the run's own state, events and fight, which it's handed, and
// keeps nothing of its own, so a Run made again from the same setup and
// choices is the same run.
// RunSteps.cpp has the map, the fights and the places' choices, and
// RunOutcomes.cpp the outcomes they're made of
class RunSteps
{
public:
    // The steps for a run with this catalog and setup, on its state, its
    // events and its fight
    RunSteps(const Catalog& catalog, const RunSetup& setup, RunState& state,
             std::vector<Event>& events, std::optional<Fight>& fight);

    // Makes a choice the run allows, adding the events it makes
    void make(const Choice& choice);

private:
    const Catalog& catalog_;
    const RunSetup& setup_;
    RunState& state_;
    std::vector<Event>& events_;
    std::optional<Fight>& fight_;

    // Goes down to the place in this column on the next level, and carries
    // out what's there
    void path(int column);

    // Wakes the PlaceEntered triggers of the hero's finds that aren't
    // broken, as the hero arrives at a place, as Run.h says
    void enterPlace();

    // Starts the run's fight at this place, against its encounter
    void startFight(const Place& place);

    // Makes a choice in the run's fight, and takes in its events
    void fightChoice(const Choice& choice);

    // Takes in the fight's events from this place in them on, and if the
    // fight is over, carries its end over to the run
    void followFight(std::size_t from);

    // Carries a fight's end over to the run: its health, its broken finds,
    // and a loss, a win, or the rewards
    void endFight();

    // Comes upon a discovery at the place the hero has just reached
    void discover();

    // Makes a choice at a camp, at a trader, among the cards offered, or at
    // a discovery
    void campChoice(const Choice& choice);
    void traderChoice(const Choice& choice);
    void rewardChoice(const Choice& choice);
    void optionChoice(const Choice& choice);

    // Carries out an outcome, as Run.h says, with the stream any of it at
    // random draws from, and for LeaveCard and MendCard the card's place in
    // the deck. Returns false once the run is lost, when nothing more is
    // carried out
    bool carryOut(const Outcome& outcome, Rng& stream, int card);

    // The ids of up to this many different cards, drawn as Run.h says an
    // offer is
    std::vector<std::string> drawOffer(int count, Rng& stream) const;

    // The id of a find drawn at random from the catalog's finds that the
    // hero hasn't got and that aren't among these, or "" when none is left,
    // which draws no number
    std::string drawFind(Rng& stream,
                         const std::vector<std::string>& besides) const;

    // Lays out a trader's wares, from the place's rewards stream
    void layOut(Rng& stream);

    // Loses the run, as its health has reached 0
    void lose();

    // Adds one of the run's own events, which are all about the hero
    void add(EventKind kind, int amount, const std::string& id = "");
};

// The rewards stream of the place at this level and column, in a run from
// this seed, as Run.h makes it
Rng rewardsStreamOf(std::uint32_t seed, int level, int column);

// The ids of the hero's finds that aren't broken, in order, as a fight
// takes them, and the places in the run's finds those came from
std::vector<std::string> unbrokenFinds(const std::vector<Find>& finds);
std::vector<std::size_t> unbrokenPlaces(const std::vector<Find>& finds);

// From Chapter 31: what's left of the pack once a fight is over, in order:
// each supply but those its events played, by the numbers its supplies,
// one for each card of the pack, in order, gave them
std::vector<std::string> unplayed(const std::vector<std::string>& pack,
                                  const std::vector<int>& supplies,
                                  const std::vector<Event>& events);

}
