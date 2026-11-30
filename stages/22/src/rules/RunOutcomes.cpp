// What each of the design's outcomes does at a place, from Chapter 16, and
// the offers, finds and wares drawn from a place's stream.
#include "RunSteps.h"
#include <algorithm>   // std::find and std::min, for finds and amounts
#include <cstddef>     // std::size_t and std::ptrdiff_t, for places
#include <iterator>    // std::size, for the rarities

// From Chapter 16, what each of the design's outcomes for places does, as
// Run.h says, and the offers, the finds at random and the traders' wares
// they draw from a place's stream
namespace rules
{

namespace
{

// Whether the id is among these
bool among(const std::vector<std::string>& ids, const std::string& id)
{
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

// The tuning's price for a card of this rarity, at a trader
int priceOf(Rarity rarity, const RunTuning& tuning)
{
    switch (rarity)
    {
    case Rarity::Uncommon:
        return tuning.uncommonPrice;
    case Rarity::Rare:
        return tuning.rarePrice;
    default:
        return tuning.commonPrice;
    }
}

}

bool RunSteps::carryOut(const Outcome& outcome, Rng& stream, int card)
{
    const auto place = static_cast<std::size_t>(card);
    switch (outcome.kind)
    {
    case OutcomeKind::Heal:
    {
        const int healed = std::min(outcome.amount,
                                    state_.maxHealth - state_.health);
        if (healed > 0)
        {
            state_.health += healed;
            add(EventKind::HealthChanged, healed);
        }
        break;
    }
    case OutcomeKind::LoseHealth:
    {
        const int lost = std::min(outcome.amount, state_.health);
        if (lost > 0)
        {
            state_.health -= lost;
            add(EventKind::HealthChanged, -lost);
        }
        if (state_.health == 0)
        {
            lose();
            return false;
        }
        break;
    }
    case OutcomeKind::GainSilver:
        if (outcome.amount > 0)
        {
            state_.silver += outcome.amount;
            add(EventKind::SilverChanged, outcome.amount);
        }
        break;
    case OutcomeKind::PaySilver:
        if (outcome.amount > 0)
        {
            state_.silver -= outcome.amount;
            add(EventKind::SilverChanged, -outcome.amount);
        }
        break;
    case OutcomeKind::GainFind:
    {
        const std::string id = outcome.find.empty()
                                   ? drawFind(stream, {})
                                   : outcome.find;
        if (!id.empty())
        {
            state_.finds.push_back(Find{id, false});
            add(EventKind::FindGained, 0, id);
        }
        break;
    }
    case OutcomeKind::AddCard:
        state_.deck.push_back(outcome.card);
        add(EventKind::CardGained, 0, outcome.card);
        break;
    case OutcomeKind::PickCard:
        state_.offer = drawOffer(outcome.amount, stream);
        if (!state_.offer.empty())
        {
            add(EventKind::CardsOffered,
                static_cast<int>(state_.offer.size()));
        }
        break;
    case OutcomeKind::LeaveCard:
    {
        const std::string id = state_.deck[place];
        state_.deck.erase(state_.deck.begin() +
                          static_cast<std::ptrdiff_t>(place));
        add(EventKind::CardLeftBehind, card, id);
        break;
    }
    case OutcomeKind::MendCard:
    {
        const CardDef* def = catalog_.findCard(state_.deck[place]);
        if (def != nullptr && !def->mended.empty())
        {
            state_.deck[place] = def->mended;
            add(EventKind::CardMended, card, def->mended);
        }
        break;
    }
    case OutcomeKind::TrimLamp:
    {
        const int raised = std::min(outcome.amount, MAX_LIGHT - state_.lamp);
        if (raised > 0)
        {
            state_.lamp += raised;
            add(EventKind::LampChanged, raised);
        }
        break;
    }
    }
    return true;
}

std::vector<std::string> RunSteps::drawOffer(int count, Rng& stream) const
{
    // The cards of each rarity that may be offered, common, uncommon and
    // rare, in the catalog's order
    const Rarity rarities[] = {Rarity::Common, Rarity::Uncommon,
                               Rarity::Rare};
    const RarityWeights& weights = setup_.tuning.rarities;
    const int weightOf[] = {weights.common, weights.uncommon, weights.rare};
    std::vector<std::string> pools[std::size(rarities)];
    for (const auto& [id, def] : catalog_.cards)
    {
        for (std::size_t rarity = 0; rarity < std::size(rarities); ++rarity)
        {
            if (def.rarity == rarities[rarity])
            {
                pools[rarity].push_back(id);
            }
        }
    }

    // A rarity first, from those with a weight and a card left, and then a
    // card of it, until the offer is full or no rarity is left
    std::vector<std::string> offer;
    while (static_cast<int>(offer.size()) < count)
    {
        std::vector<std::size_t> left;
        std::vector<int> shares;
        for (std::size_t rarity = 0; rarity < std::size(rarities); ++rarity)
        {
            if (weightOf[rarity] > 0 && !pools[rarity].empty())
            {
                left.push_back(rarity);
                shares.push_back(weightOf[rarity]);
            }
        }
        if (left.empty())
        {
            break;
        }
        std::vector<std::string>& pool =
            pools[left[static_cast<std::size_t>(stream.pick(shares))]];
        const int last = static_cast<int>(pool.size()) - 1;
        const auto picked =
            static_cast<std::ptrdiff_t>(stream.range(0, last));
        offer.push_back(pool[static_cast<std::size_t>(picked)]);
        pool.erase(pool.begin() + picked);
    }
    return offer;
}

std::string RunSteps::drawFind(Rng& stream,
                               const std::vector<std::string>& besides) const
{
    std::vector<std::string> held;
    for (const Find& find : state_.finds)
    {
        held.push_back(find.id);
    }
    std::vector<std::string> left;
    for (const auto& [id, def] : catalog_.finds)
    {
        if (!among(held, id) && !among(besides, id))
        {
            left.push_back(id);
        }
    }
    if (left.empty())
    {
        return "";
    }
    const int last = static_cast<int>(left.size()) - 1;
    return left[static_cast<std::size_t>(stream.range(0, last))];
}

void RunSteps::layOut(Rng& stream)
{
    const RunTuning& tuning = setup_.tuning;
    Stock stock;
    for (const std::string& id : drawOffer(tuning.traderCards, stream))
    {
        const CardDef* def = catalog_.findCard(id);
        const Rarity rarity = def != nullptr ? def->rarity : Rarity::Common;
        stock.cards.push_back(Ware{id, priceOf(rarity, tuning)});
    }
    std::vector<std::string> laidOut;
    for (int find = 0; find < tuning.traderFinds; ++find)
    {
        const std::string id = drawFind(stream, laidOut);
        if (id.empty())
        {
            break;
        }
        laidOut.push_back(id);
        stock.finds.push_back(Ware{id, tuning.findPrice});
    }
    stock.leavePrice = tuning.leavePrice;
    state_.stock = stock;
}

}
