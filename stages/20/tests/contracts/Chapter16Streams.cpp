// The helpers of Chapter16Helpers.h that draw from a place's streams just
// as Run.h says the rules do, so a test can say what an offer, a trader's
// wares or a find at random must be
#include <algorithm>   // std::find, for the finds the hero has
#include <cstddef>     // std::ptrdiff_t, for places in lists
#include "Chapter16Helpers.h"

using namespace rules;

Rng rewardsStream(std::uint32_t seed, int level, int column)
{
    return Rng(streamSeed(placeSeed(seed, level, column), Stream::Rewards));
}

Rng discoveriesStream(std::uint32_t seed, int level, int column)
{
    return Rng(
        streamSeed(placeSeed(seed, level, column), Stream::Discoveries));
}

std::vector<std::string> offerFrom(Rng& stream, const Catalog& catalog,
                                   const RarityWeights& weights, int count)
{
    // The cards of each rarity that may be offered, common, uncommon and
    // rare, in the catalog's order
    std::vector<std::string> pools[3];
    for (const auto& [id, card] : catalog.cards)
    {
        if (card.rarity == Rarity::Common)
        {
            pools[0].push_back(id);
        }
        else if (card.rarity == Rarity::Uncommon)
        {
            pools[1].push_back(id);
        }
        else if (card.rarity == Rarity::Rare)
        {
            pools[2].push_back(id);
        }
    }
    const int weightOf[3] = {weights.common, weights.uncommon, weights.rare};

    std::vector<std::string> offer;
    while (static_cast<int>(offer.size()) < count)
    {
        std::vector<int> rarities;
        std::vector<int> shares;
        for (int rarity = 0; rarity < 3; ++rarity)
        {
            if (weightOf[rarity] > 0 && !pools[rarity].empty())
            {
                rarities.push_back(rarity);
                shares.push_back(weightOf[rarity]);
            }
        }
        if (rarities.empty())
        {
            break;
        }
        std::vector<std::string>& pool =
            pools[rarities[static_cast<std::size_t>(stream.pick(shares))]];
        const int place = stream.range(0, static_cast<int>(pool.size()) - 1);
        offer.push_back(pool[static_cast<std::size_t>(place)]);
        pool.erase(pool.begin() + static_cast<std::ptrdiff_t>(place));
    }
    return offer;
}

std::string findFrom(Rng& stream, const Catalog& catalog,
                     const std::vector<std::string>& held)
{
    const std::vector<std::string> left = findsBut(catalog, held);
    if (left.empty())
    {
        return "";
    }
    const int place = stream.range(0, static_cast<int>(left.size()) - 1);
    return left[static_cast<std::size_t>(place)];
}

std::vector<std::string> findsBut(const Catalog& catalog,
                                  const std::vector<std::string>& ids)
{
    std::vector<std::string> left;
    for (const auto& entry : catalog.finds)
    {
        if (std::find(ids.begin(), ids.end(), entry.first) == ids.end())
        {
            left.push_back(entry.first);
        }
    }
    return left;
}
