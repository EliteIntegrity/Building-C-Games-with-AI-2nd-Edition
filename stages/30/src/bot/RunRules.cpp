// The bot's rules of thumb for a run, outside its fights, as Bot.h's
// chooseInRun() says: lean, path, suit, camp and option, with the leanings.
#include "Bot.h"
#include <algorithm>   // std::find, for the leanings
#include <cstddef>     // std::size_t, for places in lists
#include <iterator>    // std::size, for the orders of the places
#include <optional>    // std::optional, for a rule that picks nothing
#include "Count.h"

namespace bot
{

namespace
{

// The place in the legal list a rule picks, or nothing
using Picked = std::optional<std::size_t>;

// Whether the list names the card
bool names(const std::vector<std::string>& ids, const std::string& id)
{
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

// A run's choices as the bot weighs them: the View, the catalog, the
// leanings, and the legal list with which of them it may take
class Weighing
{
public:
    // Weighs these legal Choices, from this View, with these leanings
    Weighing(const rules::RunView& view,
             const std::vector<rules::Choice>& legal,
             const rules::Catalog& catalog, const Leanings& leanings)
        : view_(view), legal_(legal), catalog_(catalog), leanings_(leanings)
    {
    }

    // The ids of the cards a Choice takes: a TakeCard's or a BuyCard's
    // card, or an Option's AddCard outcomes' cards
    std::vector<std::string> cardsTaken(const rules::Choice& choice) const
    {
        std::vector<std::string> taken;
        const auto at = [](const auto& list, int place) {
            return place >= 0 && static_cast<std::size_t>(place) < list.size();
        };
        if (choice.kind == rules::ChoiceKind::TakeCard &&
            at(view_.offer, choice.card))
        {
            taken.push_back(view_.offer[static_cast<std::size_t>(choice.card)]);
        }
        if (choice.kind == rules::ChoiceKind::BuyCard &&
            at(view_.stock.cards, choice.card))
        {
            taken.push_back(
                view_.stock.cards[static_cast<std::size_t>(choice.card)].id);
        }
        const rules::OptionDef* option = optionOf(choice);
        if (option != nullptr)
        {
            for (const rules::Outcome& outcome : option->outcomes)
            {
                if (outcome.kind == rules::OutcomeKind::AddCard)
                {
                    taken.push_back(outcome.card);
                }
            }
        }
        return taken;
    }

    // The discovery's option an Option takes, or nullptr for any other
    // Choice
    const rules::OptionDef* optionOf(const rules::Choice& choice) const
    {
        const rules::DiscoveryDef* discovery =
            catalog_.findDiscovery(view_.discovery);
        if (choice.kind != rules::ChoiceKind::Option || discovery == nullptr ||
            choice.target < 0 ||
            static_cast<std::size_t>(choice.target) >=
                discovery->options.size())
        {
            return nullptr;
        }
        return &discovery->options[static_cast<std::size_t>(choice.target)];
    }

    // Whether the Choice takes a card the bot never takes
    bool shunned(const rules::Choice& choice) const
    {
        for (const std::string& id : cardsTaken(choice))
        {
            if (names(leanings_.never, id))
            {
                return true;
            }
        }
        return false;
    }

    // Whether the Choice takes a card the bot takes whenever it's offered,
    // and none it never takes: one its leanings take, or with gear, from
    // Chapter 27's first balance round, a Gear card, and from Chapter 28
    // only one that acts as each turn starts
    bool leanedTo(const rules::Choice& choice, bool gear) const
    {
        if (shunned(choice))
        {
            return false;
        }
        for (const std::string& id : cardsTaken(choice))
        {
            const rules::CardDef* card = catalog_.findCard(id);
            if (names(leanings_.take, id) ||
                (gear && card != nullptr && actsAsTurnStarts(*card)))
            {
                return true;
            }
        }
        return false;
    }

    // The first legal Choice of this kind that takes no card it never
    // takes, and that the test passes
    template <typename Test>
    Picked first(rules::ChoiceKind kind, Test test) const
    {
        for (std::size_t place = 0; place < legal_.size(); ++place)
        {
            const rules::Choice& choice = legal_[place];
            if (choice.kind == kind && !shunned(choice) && test(choice))
            {
                return place;
            }
        }
        return std::nullopt;
    }

    // lean: the first TakeCard, BuyCard or Option of a card its leanings
    // take, and with none, from Chapter 27's first balance round, the first
    // of a Gear card, from Chapter 28 one that acts as each turn starts
    Picked lean() const
    {
        const Picked leaned = leanOn(false);
        return leaned.has_value() ? leaned : leanOn(true);
    }

    // The first TakeCard, BuyCard or Option, as the phase has, of a card
    // its leanings take, or with gear, of one of those or a Gear card
    Picked leanOn(bool gear) const
    {
        const auto leaned = [&](const rules::Choice& choice) {
            return leanedTo(choice, gear);
        };
        switch (view_.phase)
        {
        case rules::RunPhase::Reward:
            return first(rules::ChoiceKind::TakeCard, leaned);
        case rules::RunPhase::Trader:
            return first(rules::ChoiceKind::BuyCard, leaned);
        case rules::RunPhase::Discovery:
            return first(rules::ChoiceKind::Option, leaned);
        case rules::RunPhase::Map:
        case rules::RunPhase::Fight:
        case rules::RunPhase::Camp:
        case rules::RunPhase::Won:
        case rules::RunPhase::Lost:
            return std::nullopt;
        }
        return std::nullopt;
    }

    // path: the Path to the place whose kind comes first in the order that
    // suits the hero's health, and a place the lamplight hides last
    Picked path() const
    {
        if (view_.phase != rules::RunPhase::Map)
        {
            return std::nullopt;
        }
        using rules::PlaceKind;
        static const PlaceKind HURT[] = {
            PlaceKind::Camp,  PlaceKind::Cache,     PlaceKind::Discovery,
            PlaceKind::Trader, PlaceKind::Fight,    PlaceKind::HardFight,
            PlaceKind::Boss};
        static const PlaceKind WELL[] = {
            PlaceKind::Fight, PlaceKind::Cache,     PlaceKind::Discovery,
            PlaceKind::Trader, PlaceKind::Camp,     PlaceKind::HardFight,
            PlaceKind::Boss};
        const PlaceKind* order =
            hurt(view_.health, view_.maxHealth) ? HURT : WELL;
        const int hidden = static_cast<int>(std::size(HURT));
        Picked best;
        int bestRank = 0;
        for (std::size_t place = 0; place < legal_.size(); ++place)
        {
            const rules::Choice& choice = legal_[place];
            if (choice.kind != rules::ChoiceKind::Path)
            {
                continue;
            }
            int rank = hidden;
            const std::optional<PlaceKind> kind = kindBelow(choice.target);
            for (int at = 0; kind.has_value() && at < hidden; ++at)
            {
                rank = order[at] == *kind ? at : rank;
            }
            if (!best.has_value() || rank < bestRank)
            {
                best = place;
                bestRank = rank;
            }
        }
        return best;
    }

    // The kind of the place at this column on the level below the hero's,
    // in the View's map, or nothing where the lamplight hides it
    std::optional<rules::PlaceKind> kindBelow(int column) const
    {
        for (const rules::PlaceView& place : view_.map)
        {
            if (place.level == view_.level + 1 && place.column == column)
            {
                return place.kind;
            }
        }
        return std::nullopt;
    }

    // Of the Choices of this kind that take a card from these ids, the
    // one whose card suits the deck best: an Attack with the most damage
    // while fewer than half the deck are attacks, or else the card with
    // the most Guard, then the cheapest
    template <typename CardOf>
    Picked suiting(rules::ChoiceKind kind, CardOf cardOf) const
    {
        int attacks = 0;
        for (const std::string& id : view_.deck)
        {
            const rules::CardDef* card = catalog_.findCard(id);
            attacks += card != nullptr &&
                               card->kind == rules::CardKind::Attack
                           ? 1
                           : 0;
        }
        const bool attack =
            attacks * 2 < static_cast<int>(view_.deck.size());
        Picked best;
        int bestMeasure = 0;
        int bestCost = 0;
        for (std::size_t place = 0; place < legal_.size(); ++place)
        {
            const rules::Choice& choice = legal_[place];
            const rules::CardDef* card =
                choice.kind == kind && !shunned(choice) ? cardOf(choice)
                                                        : nullptr;
            if (card == nullptr ||
                (attack && card->kind != rules::CardKind::Attack))
            {
                continue;
            }
            const int measure = attack ? runDamage(*card, view_.lamp)
                                       : runGuard(*card, view_.lamp);
            if (measure > 0 &&
                (!best.has_value() || measure > bestMeasure ||
                 (measure == bestMeasure && card->cost < bestCost)))
            {
                best = place;
                bestMeasure = measure;
                bestCost = card->cost;
            }
        }
        return best;
    }

    // The card a TakeCard takes, or a BuyCard buys, or nullptr
    const rules::CardDef* cardOf(const rules::Choice& choice) const
    {
        const std::vector<std::string> taken = cardsTaken(choice);
        return taken.empty() ? nullptr : catalog_.findCard(taken.front());
    }

    // suit: the card that suits the deck, and at a trader a find first
    Picked suit() const
    {
        const auto card = [&](const rules::Choice& choice) {
            return cardOf(choice);
        };
        if (view_.phase == rules::RunPhase::Reward)
        {
            return suiting(rules::ChoiceKind::TakeCard, card);
        }
        if (view_.phase != rules::RunPhase::Trader)
        {
            return std::nullopt;
        }
        const Picked find =
            first(rules::ChoiceKind::BuyFind,
                  [](const rules::Choice&) { return true; });
        return find.has_value() ? find
                                : suiting(rules::ChoiceKind::BuyCard, card);
    }

    // camp: rest when hurt, at a camp; otherwise, from Chapter 28, mend
    // the rarest card that isn't a starting card, then the dearest, and
    // with none, trim, and with neither, mend the first card it may
    Picked camp() const
    {
        if (view_.phase != rules::RunPhase::Camp)
        {
            return std::nullopt;
        }
        const auto any = [](const rules::Choice&) { return true; };
        if (hurtAtCamp(view_.health, view_.maxHealth))
        {
            return first(rules::ChoiceKind::Rest, any);
        }
        const Picked mend = rarestMend();
        if (mend.has_value())
        {
            return mend;
        }
        const Picked trim = first(rules::ChoiceKind::Trim, any);
        return trim.has_value() ? trim : first(rules::ChoiceKind::Mend, any);
    }

    // From Chapter 28: of the legal Mends of a card that isn't a starting
    // card, the one of the rarest card, then the dearest, then the first
    Picked rarestMend() const
    {
        Picked best;
        int bestRareness = 0;
        int bestCost = 0;
        for (std::size_t place = 0; place < legal_.size(); ++place)
        {
            const rules::Choice& choice = legal_[place];
            const rules::CardDef* card =
                choice.kind == rules::ChoiceKind::Mend ? deckCard(choice.card)
                                                       : nullptr;
            if (card == nullptr || card->rarity == rules::Rarity::Starter)
            {
                continue;
            }
            const int rarer = rareness(*card);
            if (!best.has_value() || rarer > bestRareness ||
                (rarer == bestRareness && card->cost > bestCost))
            {
                best = place;
                bestRareness = rarer;
                bestCost = card->cost;
            }
        }
        return best;
    }

    // The card at this place in the View's deck, or nullptr if there's
    // none there, or the catalog hasn't it
    const rules::CardDef* deckCard(int place) const
    {
        if (place < 0 || static_cast<std::size_t>(place) >= view_.deck.size())
        {
            return nullptr;
        }
        return catalog_.findCard(view_.deck[static_cast<std::size_t>(place)]);
    }

    // option: the first option, but when hurt, the first that loses no
    // health
    Picked option() const
    {
        if (view_.phase != rules::RunPhase::Discovery)
        {
            return std::nullopt;
        }
        const bool sparing = hurt(view_.health, view_.maxHealth);
        return first(rules::ChoiceKind::Option,
                     [&](const rules::Choice& choice) {
                         const rules::OptionDef* option = optionOf(choice);
                         if (!sparing || option == nullptr)
                         {
                             return true;
                         }
                         for (const rules::Outcome& outcome : option->outcomes)
                         {
                             if (outcome.kind ==
                                 rules::OutcomeKind::LoseHealth)
                             {
                                 return false;
                             }
                         }
                         return true;
                     });
    }

    // With no rule to pick: the first Choice that takes no card it never
    // takes, or the first, if every one does
    std::size_t fallback() const
    {
        for (std::size_t place = 0; place < legal_.size(); ++place)
        {
            if (!shunned(legal_[place]))
            {
                return place;
            }
        }
        return 0;
    }

private:
    const rules::RunView& view_;
    const std::vector<rules::Choice>& legal_;
    const rules::Catalog& catalog_;
    const Leanings& leanings_;
};

}

rules::Choice chooseInRun(const rules::RunView& view,
                          const std::vector<rules::Choice>& legal,
                          const rules::Catalog& catalog,
                          const Leanings& leanings)
{
    const Weighing weighing(view, legal, catalog, leanings);
    for (const Rule rule : RULES)
    {
        Picked picked;
        switch (rule)
        {
        case Rule::Lean:
            picked = weighing.lean();
            break;
        case Rule::Path:
            picked = weighing.path();
            break;
        case Rule::Suit:
            picked = weighing.suit();
            break;
        case Rule::Camp:
            picked = weighing.camp();
            break;
        case Rule::Option:
            picked = weighing.option();
            break;
        case Rule::Finish:
        case Rule::Block:
        case Rule::Ready:
        case Rule::Hit:
        case Rule::Light:
            break;   // a fight's rules, which chooseInFight() weighs
        }
        if (picked.has_value())
        {
            return legal[*picked];
        }
    }
    return legal[weighing.fallback()];
}

}
