// The practice fights: their foes and decks, their names in a save, and the
// setup each fight starts from.
#pragma once
#include <cstdint>   // std::uint32_t, for the seed
#include <optional>  // std::optional, for a name that's no foe's or deck's
#include <string>    // std::string, for card ids and foes' names
#include <vector>    // std::vector, for the deck and the finds
#include "Catalog.h"
#include "Fight.h"

namespace rules
{

// Whom the game's fights are against until runs arrive
enum class Foe
{
    PaleCrawler,   // one Pale Crawler
    DripBats,      // two Drip Bats, side by side
    TunnelWorm,    // one Tunnel Worm, from Chapter 12
    SwarmMother,   // one Swarm Mother, who calls Drip Bats, from Chapter 12
};

// Every foe, in the order the game offers them
inline constexpr Foe FOES[] = {Foe::PaleCrawler, Foe::DripBats,
                               Foe::TunnelWorm, Foe::SwarmMother};

// The decks the game's fights can be played with until runs arrive
enum class Deck
{
    Starting,    // the starting deck, from the tuning
    EveryCard,   // one of every card in the catalog
};

// Every deck, in the order the game offers them
inline constexpr Deck DECKS[] = {Deck::Starting, Deck::EveryCard};

// How one of the game's fights begins: whom it's against, the deck the
// hero brings, and the ids of the hero's finds, which the game's choice
// keeps to one or none
struct FightStart
{
    Foe foe = Foe::PaleCrawler;
    Deck deck = Deck::Starting;
    std::vector<std::string> finds;

    bool operator==(const FightStart&) const = default;
};

// The foe's short name, which the game's record files and the runner's
// command line call it by: "crawler", "bats", "worm" or "mother"
std::string foeName(Foe foe);

// The foe with this short name, or nothing if no foe has it
std::optional<Foe> foeNamed(const std::string& name);

// The ids of the enemies a fight against the foe is against, from left to
// right
std::vector<std::string> foeEnemies(Foe foe);

// The deck's short name, which a saved fight calls it by: "starting" or
// "every_card"
std::string deckName(Deck deck);

// The deck with this short name, or nothing if no deck has it
std::optional<Deck> deckNamed(const std::string& name);

// The ids of the cards in the deck: the starting deck as it's given, or one
// of every card in the catalog, in the catalog's order, which is by id
std::vector<std::string> deckCards(
    Deck deck, const Catalog& catalog,
    const std::vector<std::string>& startingDeck);

// The name of the file the game saves a record of a fight against the foe
// in: the foe's short name, a dash and the fight's seed, as in bats-7.txt
std::string recordFileName(Foe foe, std::uint32_t seed);

// The foe a record file's name says its fight was against, as
// recordFileName() names them: the one whose short name is the part before
// the name's first dash. Nothing if there's no dash, or that's no foe's
// name. It's given the file's name without its folders
std::optional<Foe> foeOfRecordFile(const std::string& fileName);

// The fight the game plays until runs arrive: this deck, shuffled from this
// seed, against the foe, with this health, which is the most health too,
// the Light a run starts with, which is FightSetup's own, and these finds.
// The deck and the health are the tuning's, from the data files. The game
// plays it and the runner replays its records, so both make it here, and a
// record of it replays to the same end in either
FightSetup starterFight(Foe foe, const std::vector<std::string>& deck,
                        int health, std::uint32_t seed,
                        const std::vector<std::string>& finds = {});

// The fight the game plays from how it began, as above, with the deck the
// start names, made from the catalog and the tuning's starting deck
FightSetup starterFight(const FightStart& start, const Catalog& catalog,
                        const std::vector<std::string>& startingDeck,
                        int health, std::uint32_t seed);

}
