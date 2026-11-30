// The practice fights' foes and decks, by name, and the setup of each fight,
// as StarterFight.h says.
#include "StarterFight.h"
#include <cstddef>   // std::size_t, for where a file's name has its dash

namespace rules
{

std::string foeName(Foe foe)
{
    switch (foe)
    {
    case Foe::PaleCrawler:
        return "crawler";
    case Foe::DripBats:
        return "bats";
    case Foe::TunnelWorm:
        return "worm";
    case Foe::SwarmMother:
        return "mother";
    }
    return "foe " + std::to_string(static_cast<int>(foe));
}

std::optional<Foe> foeNamed(const std::string& name)
{
    for (const Foe foe : FOES)
    {
        if (foeName(foe) == name)
        {
            return foe;
        }
    }
    return std::nullopt;
}

std::vector<std::string> foeEnemies(Foe foe)
{
    switch (foe)
    {
    case Foe::PaleCrawler:
        return {"pale_crawler"};
    case Foe::DripBats:
        return {"drip_bat", "drip_bat"};
    case Foe::TunnelWorm:
        return {"tunnel_worm"};
    case Foe::SwarmMother:
        return {"swarm_mother"};
    }
    return {};
}

std::string deckName(Deck deck)
{
    switch (deck)
    {
    case Deck::Starting:
        return "starting";
    case Deck::EveryCard:
        return "every_card";
    }
    return "deck " + std::to_string(static_cast<int>(deck));
}

std::optional<Deck> deckNamed(const std::string& name)
{
    for (const Deck deck : DECKS)
    {
        if (deckName(deck) == name)
        {
            return deck;
        }
    }
    return std::nullopt;
}

std::vector<std::string> deckCards(
    Deck deck, const Catalog& catalog,
    const std::vector<std::string>& startingDeck)
{
    if (deck == Deck::Starting)
    {
        return startingDeck;
    }

    // The catalog keeps its cards by id, so this order is the same on every
    // computer
    std::vector<std::string> every;
    for (const auto& entry : catalog.cards)
    {
        every.push_back(entry.first);
    }
    return every;
}

std::string recordFileName(Foe foe, std::uint32_t seed)
{
    return foeName(foe) + "-" + std::to_string(seed) + ".txt";
}

std::optional<Foe> foeOfRecordFile(const std::string& fileName)
{
    const std::size_t dash = fileName.find('-');
    if (dash == std::string::npos)
    {
        return std::nullopt;
    }
    return foeNamed(fileName.substr(0, dash));
}

FightSetup starterFight(Foe foe, const std::vector<std::string>& deck,
                        int health, std::uint32_t seed,
                        const std::vector<std::string>& finds)
{
    FightSetup setup;
    setup.enemies = foeEnemies(foe);
    setup.deck = deck;
    setup.health = health;
    setup.maxHealth = health;
    setup.seed = seed;
    setup.finds = finds;
    return setup;
}

FightSetup starterFight(const FightStart& start, const Catalog& catalog,
                        const std::vector<std::string>& startingDeck,
                        int health, std::uint32_t seed)
{
    return starterFight(start.foe,
                        deckCards(start.deck, catalog, startingDeck), health,
                        seed, start.finds);
}

}
