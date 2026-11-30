// The run's View, from Chapter 26: what the caver can see of a run, as far
// as the lamplight reaches, in a header of its own beside the fight's.
#pragma once
#include <optional>  // std::optional, for what the lamp hides
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for the deck, the finds, the map and,
                     // from Chapter 31, the pack
#include "Find.h"
#include "Map.h"     // PlaceKind, for a place's kind

namespace rules
{

// From Chapter 26, the run's View and what it holds are here, rather than
// in Run.h, which is a front: the bot may read a View, but no front, so it
// can see a run only as the screens do, through this.

// From Chapter 31: how many supplies the pack holds, as docs/DESIGN.md's
// "Supplies" says. It's here, rather than in Run.h, so the words part can
// say it, as a player knows it
constexpr int PACK_SIZE = 2;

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

    // From Chapter 31: the ids of the supplies in the pack, in the order
    // they were packed, as RunState's
    std::vector<std::string> pack;

    bool operator==(const RunView&) const = default;
};

}
