// The bot's rules of thumb for a fight, as Bot.h's chooseInFight() says:
// finish, block, ready, hit and light, and the names of all ten.
#include "Bot.h"
#include <cstddef>     // std::size_t, for places in lists
#include <optional>    // std::optional, for a rule that picks nothing
#include "Count.h"

namespace bot
{

namespace
{

// A legal Play, with the definition of the card it plays
struct Play
{
    std::size_t place = 0;              // in the legal list
    const rules::Choice* choice = nullptr;
    const rules::CardDef* card = nullptr;
};

// The place in the legal list a rule picks, or nothing
using Picked = std::optional<std::size_t>;

// The legal Plays of cards in the View's hand that the catalog has, in the
// list's order
std::vector<Play> playsIn(const rules::FightView& view,
                          const std::vector<rules::Choice>& legal,
                          const rules::Catalog& catalog)
{
    std::vector<Play> plays;
    for (std::size_t place = 0; place < legal.size(); ++place)
    {
        const rules::Choice& choice = legal[place];
        if (choice.kind != rules::ChoiceKind::Play || choice.card < 0 ||
            choice.card >= static_cast<int>(view.hand.size()))
        {
            continue;
        }
        const std::string& id =
            view.hand[static_cast<std::size_t>(choice.card)].id;
        const rules::CardDef* card = catalog.findCard(id);
        if (card != nullptr)
        {
            plays.push_back(Play{place, &choice, card});
        }
    }
    return plays;
}

// Of the plays a test lets through, the one with the most of a measure,
// then the cheapest, then the first in the list. The test gives a play's
// measure, or nothing to leave it out
template <typename Measure>
Picked mostThenCheapest(const std::vector<Play>& plays, Measure measure)
{
    Picked best;
    int bestMeasure = 0;
    int bestCost = 0;
    for (const Play& play : plays)
    {
        const std::optional<int> measured = measure(play);
        if (!measured.has_value())
        {
            continue;
        }
        const int cost = play.card->cost;
        if (!best.has_value() || *measured > bestMeasure ||
            (*measured == bestMeasure && cost < bestCost))
        {
            best = play.place;
            bestMeasure = *measured;
            bestCost = cost;
        }
    }
    return best;
}

// finish: the cheapest play whose hit on a living enemy it reaches is at
// least that enemy's health and Guard together
Picked finish(const rules::FightView& view, const std::vector<Play>& plays)
{
    return mostThenCheapest(plays, [&](const Play& play) {
        for (std::size_t enemy = 0; enemy < view.enemies.size(); ++enemy)
        {
            const rules::EnemyView& foe = view.enemies[enemy];
            const int hit = hitOn(*play.card, play.choice->target,
                                  static_cast<int>(enemy), view);
            if (living(foe) && hit >= foe.health + foe.guard)
            {
                return std::optional<int>(0);
            }
        }
        return std::optional<int>();
    });
}

// block: when what's coming is more than the hero's Guard, the play with
// the most Guard, then the cheapest
Picked block(const rules::FightView& view, const std::vector<Play>& plays,
             const rules::Catalog& catalog)
{
    if (coming(view, catalog) <= view.guard)
    {
        return std::nullopt;
    }
    return mostThenCheapest(plays, [&](const Play& play) {
        const int guard = fightGuard(*play.card, view);
        return guard > 0 ? std::optional<int>(guard) : std::nullopt;
    });
}

// Whether the card gives the hero Might or Footing, by an ApplyStatus that
// holds at this Light, aimed at Self or the Hero
bool readies(const rules::CardDef& card, int light)
{
    for (const rules::Effect& effect : card.effects)
    {
        if (effect.kind == rules::EffectKind::ApplyStatus &&
            holds(effect, light) &&
            (effect.status == rules::Status::Might ||
             effect.status == rules::Status::Footing) &&
            (effect.target == rules::Target::Self ||
             effect.target == rules::Target::Hero))
        {
            return true;
        }
    }
    return false;
}

// ready: the first play of Gear, or of a card that gives the hero Might or
// Footing
Picked ready(const rules::FightView& view, const std::vector<Play>& plays)
{
    for (const Play& play : plays)
    {
        if (play.card->kind == rules::CardKind::Gear ||
            readies(*play.card, view.light))
        {
            return play.place;
        }
    }
    return std::nullopt;
}

// hit: of the plays at the enemy nearest death, or with NO_TARGET, whose
// harm on it is above 0, the one with the most harm, then the cheapest
Picked hit(const rules::FightView& view, const std::vector<Play>& plays)
{
    const int nearest = nearestDeath(view);
    if (nearest == NO_ENEMY)
    {
        return std::nullopt;
    }
    return mostThenCheapest(plays, [&](const Play& play) {
        const int target = play.choice->target;
        if (target != nearest && target != rules::NO_TARGET)
        {
            return std::optional<int>();
        }
        const int harm = harmOn(*play.card, target, nearest, view);
        return harm > 0 ? std::optional<int>(harm) : std::nullopt;
    });
}

// light: below MAX_LIGHT, the first play of a card that raises the Light
Picked light(const rules::FightView& view, const std::vector<Play>& plays)
{
    if (view.light >= rules::MAX_LIGHT)
    {
        return std::nullopt;
    }
    for (const Play& play : plays)
    {
        if (raisesLight(*play.card, view.light))
        {
            return play.place;
        }
    }
    return std::nullopt;
}

}

rules::Choice chooseInFight(const rules::FightView& view,
                            const std::vector<rules::Choice>& legal,
                            const rules::Catalog& catalog)
{
    const std::vector<Play> plays = playsIn(view, legal, catalog);
    for (const Rule rule : RULES)
    {
        Picked picked;
        switch (rule)
        {
        case Rule::Finish:
            picked = finish(view, plays);
            break;
        case Rule::Block:
            picked = block(view, plays, catalog);
            break;
        case Rule::Ready:
            picked = ready(view, plays);
            break;
        case Rule::Hit:
            picked = hit(view, plays);
            break;
        case Rule::Light:
            picked = light(view, plays);
            break;
        case Rule::Lean:
        case Rule::Path:
        case Rule::Suit:
        case Rule::Camp:
        case Rule::Option:
            break;   // a run's rules, which a fight has none of
        }
        if (picked.has_value())
        {
            return legal[*picked];
        }
    }
    return legal.front();
}

const char* ruleName(Rule rule)
{
    switch (rule)
    {
    case Rule::Finish:
        return "finish";
    case Rule::Block:
        return "block";
    case Rule::Ready:
        return "ready";
    case Rule::Hit:
        return "hit";
    case Rule::Light:
        return "light";
    case Rule::Lean:
        return "lean";
    case Rule::Path:
        return "path";
    case Rule::Suit:
        return "suit";
    case Rule::Camp:
        return "camp";
    case Rule::Option:
        return "option";
    }
    return "";
}

}
