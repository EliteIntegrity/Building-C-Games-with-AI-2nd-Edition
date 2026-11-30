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
    }
    return {};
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
                        int health, std::uint32_t seed)
{
    FightSetup setup;
    setup.enemies = foeEnemies(foe);
    setup.deck = deck;
    setup.health = health;
    setup.maxHealth = health;
    setup.seed = seed;
    return setup;
}

}
