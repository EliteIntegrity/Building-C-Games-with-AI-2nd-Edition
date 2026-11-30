// The front of a fight, as Fight.h says: which choices it allows, making
// each one through FightSteps, and its state, View and record.
#include "Fight.h"
#include <algorithm>   // std::clamp and std::stable_sort, for the Light and
                       // the View's draw pile
#include <cassert>     // assert, for what the constructor requires
#include <cstddef>     // std::size_t, for places in the fight
#include "Amounts.h"
#include "Describe.h"
#include "Enemy.h"
#include "FightSteps.h"
#include "Hash.h"
#include "PerkRules.h"

namespace rules
{

namespace
{

// The definition of the card at this place in the hand, or nullptr if
// there's no card there
const CardDef* cardAt(const FightState& state, const Catalog& catalog,
                      int place)
{
    if (place < 0 || place >= static_cast<int>(state.hand.size()))
    {
        return nullptr;
    }
    return catalog.findCard(state.hand[static_cast<std::size_t>(place)].id);
}

// Whether a choice to play a card is allowed, as canApply() says: the card
// is in the hand, the Stamina left pays for it, and it's played at a living
// enemy if it needs a target, or with NO_TARGET if not
bool canPlay(const FightState& state, const Catalog& catalog,
             const Choice& choice)
{
    const CardDef* card = cardAt(state, catalog, choice.card);
    if (card == nullptr || card->cost > state.stamina)
    {
        return false;
    }
    if (!needsTarget(*card))
    {
        return choice.target == NO_TARGET;
    }
    return choice.target >= 0 &&
           choice.target < static_cast<int>(state.enemies.size()) &&
           state.enemies[static_cast<std::size_t>(choice.target)].health > 0;
}

// Whether a dev screen's SetHealth is allowed, as canApply() says: its
// target is the hero, with NO_TARGET, or a living enemy, and its amount is
// from 1 to their most health
bool canSetHealth(const FightState& state, const Choice& choice)
{
    int most = state.maxHealth;
    if (choice.target != NO_TARGET)
    {
        if (choice.target < 0 ||
            choice.target >= static_cast<int>(state.enemies.size()))
        {
            return false;
        }
        const Enemy& enemy =
            state.enemies[static_cast<std::size_t>(choice.target)];
        if (enemy.health <= 0)
        {
            return false;
        }
        most = enemy.maxHealth;
    }
    return choice.amount >= 1 && choice.amount <= most;
}

// The move an enemy has planned to make in the enemies' turn, or nullptr if
// it has none
const MoveDef* plannedMove(const Enemy& enemy, const Catalog& catalog)
{
    const EnemyDef* def = catalog.findEnemy(enemy.id);
    if (def == nullptr || enemy.planned.empty())
    {
        return nullptr;
    }
    return def->findMove(enemy.planned);
}

// The effect a move's number comes from where the lamp shows it in full, as
// View.h says: for an Attack, its first Damage effect whose condition holds
// at this Light, and for a Guard move, its first Guard effect whose
// condition holds. None for a Trick, or for a move without such an effect
const Effect* shownEffect(const MoveDef& move, int light)
{
    if (move.kind == MoveKind::Trick)
    {
        return nullptr;
    }
    const EffectKind shown = move.kind == MoveKind::Attack
                                 ? EffectKind::Damage
                                 : EffectKind::Guard;
    for (const Effect& effect : move.effects)
    {
        if (effect.kind == shown && conditionHolds(effect, light))
        {
            return &effect;
        }
    }
    return nullptr;
}

}

Fight::Fight(const Catalog& catalog, const FightSetup& setup)
    : catalog_(&catalog), shuffles_(setup.shuffleDeck),
      nextNumber_(static_cast<int>(setup.deck.size())),
      takeBacks_(setup.takeBacks)
{
    state_.health = setup.health;
    state_.maxHealth = setup.maxHealth;

    // The setup must start the Light from 0 to MAX_LIGHT, as checkSetup()
    // makes sure. If it doesn't, Debug builds stop here and Release builds
    // keep the Light in that range
    assert(setup.light >= 0 && setup.light <= MAX_LIGHT);
    state_.light = std::clamp(setup.light, 0, MAX_LIGHT);

    state_.seed = setup.seed;
    state_.shuffleStream = Rng(streamSeed(setup.seed, Stream::Shuffles));
    state_.fightStream = Rng(streamSeed(setup.seed, Stream::Fights));

    for (const std::string& id : setup.enemies)
    {
        // The setup must only name enemies the catalog has, as
        // checkSetup() makes sure. If it names another, Debug builds stop
        // here and Release builds leave it out
        const EnemyDef* def = catalog.findEnemy(id);
        assert(def != nullptr);
        if (def == nullptr)
        {
            continue;
        }

        Enemy enemy;
        enemy.id = id;
        enemy.health = def->health;
        enemy.maxHealth = def->health;
        state_.enemies.push_back(enemy);
    }

    // The deck becomes the draw pile, in its order, and each card's number
    // is its place in the deck. As with the enemies, Debug builds stop at a
    // card the catalog doesn't have, and Release builds leave it out
    for (std::size_t place = 0; place < setup.deck.size(); ++place)
    {
        const std::string& id = setup.deck[place];
        const CardDef* def = catalog.findCard(id);
        assert(def != nullptr);
        if (def == nullptr)
        {
            continue;
        }
        state_.drawPile.push_back(Card{id, static_cast<int>(place)});
    }

    // The hero's finds, in the setup's order, none of them broken. As
    // before, a find the catalog doesn't have stops Debug builds
    for (const std::string& id : setup.finds)
    {
        const FindDef* def = catalog.findFind(id);
        assert(def != nullptr);
        if (def == nullptr)
        {
            continue;
        }
        state_.finds.push_back(Find{id, false});
    }

    // From Chapter 31, the supplies come into the hand as it starts, each a
    // card the catalog has, as checkSetup() makes sure. As before, one it
    // doesn't have stops Debug builds, and Release builds leave it out
    std::vector<std::string> supplies;
    for (const std::string& id : setup.supplies)
    {
        assert(catalog.findCard(id) != nullptr);
        if (catalog.findCard(id) != nullptr)
        {
            supplies.push_back(id);
        }
    }
    FightSteps(catalog, state_, events_, shuffles_, nextNumber_)
        .start(supplies);
}

bool Fight::canApply(const Choice& choice) const
{
    if (state_.over)
    {
        return false;
    }
    switch (choice.kind)
    {
    case ChoiceKind::EndTurn:
        return true;
    case ChoiceKind::Play:
        return canPlay(state_, *catalog_, choice);
    case ChoiceKind::GiveCard:
        return catalog_->findCard(choice.id) != nullptr;
    case ChoiceKind::SetHealth:
        return canSetHealth(state_, choice);

    // From Chapter 25, a run's choices, named so that every kind is, as
    // docs/SAME.md says: a fight never makes one
    case ChoiceKind::Path:
    case ChoiceKind::TakeCard:
    case ChoiceKind::SkipCards:
    case ChoiceKind::Rest:
    case ChoiceKind::Mend:
    case ChoiceKind::Trim:
    case ChoiceKind::BuyCard:
    case ChoiceKind::BuyFind:
    case ChoiceKind::LeaveCard:
    case ChoiceKind::MoveOn:
    case ChoiceKind::Option:
    case ChoiceKind::PackCard:
        return false;
    }
    return false;
}

bool Fight::apply(const Choice& choice)
{
    if (!canApply(choice))
    {
        return false;
    }

    // From Chapter 16, the fight as it is now is kept, so the choice can be
    // taken back, until the turn ends. Ending it is final, so it lets go of
    // everything kept, and is never taken back itself. A fight that allows
    // no take-back, as a run's doesn't, keeps nothing
    if (choice.kind == ChoiceKind::EndTurn)
    {
        before_.clear();
    }
    else if (takeBacks_)
    {
        before_.push_back(Before{state_, events_.size(), nextNumber_});
    }

    choices_.push_back(choice);
    FightSteps steps(*catalog_, state_, events_, shuffles_, nextNumber_);
    switch (choice.kind)
    {
    case ChoiceKind::EndTurn:
        steps.endTurn();
        break;
    case ChoiceKind::Play:
        steps.play(choice);
        break;
    case ChoiceKind::GiveCard:
        steps.giveCard(choice);
        break;
    case ChoiceKind::SetHealth:
        steps.setHealth(choice);
        break;

    // From Chapter 25, a run's choices, which canApply() refuses, so none
    // comes this far
    case ChoiceKind::Path:
    case ChoiceKind::TakeCard:
    case ChoiceKind::SkipCards:
    case ChoiceKind::Rest:
    case ChoiceKind::Mend:
    case ChoiceKind::Trim:
    case ChoiceKind::BuyCard:
    case ChoiceKind::BuyFind:
    case ChoiceKind::LeaveCard:
    case ChoiceKind::MoveOn:
    case ChoiceKind::Option:
    case ChoiceKind::PackCard:
        break;
    }
    return true;
}

const FightState& Fight::state() const
{
    return state_;
}

const std::vector<Event>& Fight::events() const
{
    return events_;
}

const std::vector<Choice>& Fight::choices() const
{
    return choices_;
}

FightView Fight::view() const
{
    FightView view;
    view.health = state_.health;
    view.maxHealth = state_.maxHealth;
    view.guard = state_.guard;
    view.stamina = state_.stamina;
    view.light = state_.light;
    view.visibility = visibility();
    view.turn = state_.turn;
    view.over = state_.over;
    view.won = state_.won;
    view.statuses = state_.statuses;

    for (std::size_t place = 0; place < state_.enemies.size(); ++place)
    {
        const Enemy& enemy = state_.enemies[place];
        view.enemies.push_back(
            EnemyView{enemy.id, enemy.health, enemy.maxHealth, enemy.guard,
                      seenIntention(static_cast<int>(place)),
                      enemy.statuses});
    }

    // The draw pile is sorted by number, so the order its cards will be
    // drawn in stays a secret. A stable sort, like everything in the
    // rules, so it comes out the same with every compiler
    view.hand = state_.hand;
    view.drawPile = state_.drawPile;
    std::stable_sort(view.drawPile.begin(), view.drawPile.end(),
                     [](const Card& a, const Card& b)
                     { return a.number < b.number; });
    view.discardPile = state_.discardPile;
    view.usedUpPile = state_.usedUpPile;
    view.inPlay = state_.inPlay;
    view.finds = state_.finds;
    view.supplies = state_.supplies;
    return view;
}

Visibility Fight::visibility() const
{
    if (state_.light >= BRIGHT_LIGHT)
    {
        return Visibility::Bright;
    }
    if (state_.light >= 1)
    {
        return Visibility::Dim;
    }
    return Visibility::Dark;
}

Intention Fight::seenIntention(int enemy) const
{
    if (enemy < 0 || enemy >= static_cast<int>(state_.enemies.size()))
    {
        return Intention{};
    }
    // An enemy that won't move shows nothing at all. One that will shows
    // that much whatever the Light, since the player could tell anyway
    const Enemy& seen = state_.enemies[static_cast<std::size_t>(enemy)];
    const MoveDef* move = plannedMove(seen, *catalog_);
    if (seen.health <= 0 || move == nullptr)
    {
        return Intention{};
    }
    Intention intention;
    intention.acts = true;
    const Visibility lamp = visibility();
    if (lamp == Visibility::Dark)
    {
        return intention;
    }

    // The Dim shows only the kind of move, unless the hero has
    // SeeIntentionsInDim, which shows it in full, as the Bright does. In
    // full, it says which move it is, and an Attack shows what one hit would
    // deal the hero, and how many times it lands, and a Guard move the Guard
    // it would give, each with the parts its number is made of, counted as
    // the hit's or the Guard's will be. The number never shows in the Dark,
    // so it has no Dark part
    intention.kind = move->kind;
    const bool full =
        lamp == Visibility::Bright || seesInFullInDim(state_, *catalog_);
    if (full)
    {
        intention.move = move->id;   // which move it is, as View.h says
    }
    const Effect* shown = full ? shownEffect(*move, state_.light) : nullptr;
    if (shown == nullptr)
    {
        return intention;
    }
    if (move->kind == MoveKind::Attack)
    {
        intention.parts =
            hitParts(state_, *catalog_, shown->amount, enemy, HERO);
        intention.hits = shown->times;
    }
    else
    {
        intention.parts = guardParts(state_, shown->amount, enemy);
    }
    intention.amount = partsTotal(intention.parts);
    return intention;
}

std::uint32_t Fight::seed() const
{
    return state_.seed;
}

std::uint64_t Fight::hash() const
{
    return fnv1a(state_.describe() + eventsText(events_));
}

std::string checkSetup(const Catalog& catalog, const FightSetup& setup)
{
    if (setup.enemies.empty())
    {
        return "The setup names no enemies";
    }
    if (setup.enemies.size() > static_cast<std::size_t>(MOST_ENEMIES))
    {
        return "The setup names " + std::to_string(setup.enemies.size()) +
               " enemies, more than the " + std::to_string(MOST_ENEMIES) +
               " that can be alive at once";
    }
    for (const std::string& id : setup.enemies)
    {
        if (catalog.findEnemy(id) == nullptr)
        {
            return "The setup names \"" + id +
                   "\", which isn't an enemy in the catalog";
        }
    }
    for (const std::string& id : setup.deck)
    {
        if (catalog.findCard(id) == nullptr)
        {
            return "The setup's deck names \"" + id +
                   "\", which isn't a card in the catalog";
        }
    }
    for (const std::string& id : setup.finds)
    {
        if (catalog.findFind(id) == nullptr)
        {
            return "The setup's finds name \"" + id +
                   "\", which isn't a find in the catalog";
        }
    }
    for (const std::string& id : setup.supplies)
    {
        const CardDef* card = catalog.findCard(id);
        if (card == nullptr || !card->usedUp)
        {
            return "The setup's supplies name \"" + id +
                   "\", which isn't a card in the catalog marked Used up";
        }
    }
    if (setup.light < 0 || setup.light > MAX_LIGHT)
    {
        return "The setup starts the Light at " +
               std::to_string(setup.light) + ", outside 0 to " +
               std::to_string(MAX_LIGHT);
    }
    return "";
}

}
