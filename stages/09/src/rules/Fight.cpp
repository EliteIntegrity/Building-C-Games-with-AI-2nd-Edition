#include "Fight.h"
#include <algorithm>   // std::clamp and std::stable_sort, for the Light and
                       // the View's draw pile
#include <cassert>     // assert, for what the constructor requires
#include <cstddef>     // std::size_t, for places in the fight
#include <optional>    // std::optional, for an intention's number
#include "Enemy.h"
#include "FightSteps.h"
#include "Hash.h"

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

// The move an enemy makes next: the one named at its place in its pattern,
// or nullptr if it has no pattern
const MoveDef* nextMove(const Enemy& enemy, const Catalog& catalog)
{
    const EnemyDef* def = catalog.findEnemy(enemy.id);
    if (def == nullptr || def->pattern.empty())
    {
        return nullptr;
    }
    const std::size_t at =
        static_cast<std::size_t>(enemy.patternPlace) % def->pattern.size();
    return def->findMove(def->pattern[at]);
}

// The number the Bright shows for a move: the amount of its first Damage
// effect, for an Attack, or of its first Guard effect, for a Guard move. A
// Trick has none, and so does a move without such an effect
std::optional<int> numberOf(const MoveDef& move)
{
    if (move.kind == MoveKind::Trick)
    {
        return std::nullopt;
    }
    const EffectKind shown = move.kind == MoveKind::Attack
                                 ? EffectKind::Damage
                                 : EffectKind::Guard;
    for (const Effect& effect : move.effects)
    {
        if (effect.kind == shown)
        {
            return effect.amount;
        }
    }
    return std::nullopt;
}

// "yes" or "no", for describe()
const char* yesOrNo(bool value)
{
    return value ? "yes" : "no";
}

// An id in double quotes, with a backslash before any quote or backslash in
// it, so no id can be mistaken for the text around it
std::string quoted(const std::string& id)
{
    std::string text = "\"";
    for (const char letter : id)
    {
        if (letter == '"' || letter == '\\')
        {
            text += '\\';
        }
        text += letter;
    }
    return text + "\"";
}

// A pile, or the hand, as describe() writes it: its name, how many cards it
// holds, and each card's id and number, in order
std::string pileText(const char* name, const std::vector<Card>& pile)
{
    std::string text =
        std::string(name) + " (" + std::to_string(pile.size()) + "):";
    for (const Card& card : pile)
    {
        text += " " + quoted(card.id) + "#" + std::to_string(card.number);
    }
    return text + "\n";
}

// The name of an event's kind, as the text that hash() reads writes it, so
// new kinds added anywhere in the list leave the old names as they were. A
// kind missing here is written as its number, so it's still told apart
std::string kindName(EventKind kind)
{
    switch (kind)
    {
    case EventKind::FightStarted:
        return "FightStarted";
    case EventKind::TurnStarted:
        return "TurnStarted";
    case EventKind::TurnEnded:
        return "TurnEnded";
    case EventKind::Drew:
        return "Drew";
    case EventKind::Played:
        return "Played";
    case EventKind::Discarded:
        return "Discarded";
    case EventKind::DrawPileRefilled:
        return "DrawPileRefilled";
    case EventKind::Shuffled:
        return "Shuffled";
    case EventKind::StaminaChanged:
        return "StaminaChanged";
    case EventKind::LightChanged:
        return "LightChanged";
    case EventKind::GuardGained:
        return "GuardGained";
    case EventKind::GuardLost:
        return "GuardLost";
    case EventKind::Damaged:
        return "Damaged";
    case EventKind::Died:
        return "Died";
    case EventKind::EnemyMoved:
        return "EnemyMoved";
    case EventKind::FightWon:
        return "FightWon";
    case EventKind::FightLost:
        return "FightLost";
    }
    return "kind " + std::to_string(static_cast<int>(kind));
}

// Every field of every event, in order, a line each, for hash()
std::string eventsText(const std::vector<Event>& events)
{
    std::string text = "events (" + std::to_string(events.size()) + "):\n";
    for (const Event& event : events)
    {
        text += "  " + kindName(event.kind) + ", who " +
                std::to_string(event.who) + ", amount " +
                std::to_string(event.amount) + ", blocked " +
                std::to_string(event.blocked) + ", card " +
                quoted(event.card.id) + "#" +
                std::to_string(event.card.number) + "\n";
    }
    return text;
}

}

std::string FightState::describe() const
{
    std::string text = "turn " + std::to_string(turn) + ", over: " +
                       yesOrNo(over) + ", won: " + yesOrNo(won) + "\n";
    text += "hero: health " + std::to_string(health) + "/" +
            std::to_string(maxHealth) + ", guard " + std::to_string(guard) +
            ", stamina " + std::to_string(stamina) + "\n";
    text += "light " + std::to_string(light) + "\n";

    text += "enemies (" + std::to_string(enemies.size()) + "):\n";
    for (std::size_t place = 0; place < enemies.size(); ++place)
    {
        const Enemy& enemy = enemies[place];
        text += "  " + std::to_string(place) + ": " + quoted(enemy.id) +
                ", health " + std::to_string(enemy.health) + "/" +
                std::to_string(enemy.maxHealth) + ", guard " +
                std::to_string(enemy.guard) + ", pattern place " +
                std::to_string(enemy.patternPlace) + "\n";
    }

    text += pileText("draw pile", drawPile);
    text += pileText("hand", hand);
    text += pileText("discard pile", discardPile);

    // The streams are made from the seed, so the seed and how many numbers
    // each has used say all there is to say about them
    text += "seed " + std::to_string(seed) + ", shuffles used " +
            std::to_string(shuffleStream.used()) + ", fights used " +
            std::to_string(fightStream.used()) + "\n";
    return text;
}

Fight::Fight(const Catalog& catalog, const FightSetup& setup)
    : catalog_(&catalog), shuffles_(setup.shuffleDeck)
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

    FightSteps(catalog, state_, events_, shuffles_).start();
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
    }
    return false;
}

bool Fight::apply(const Choice& choice)
{
    if (!canApply(choice))
    {
        return false;
    }

    choices_.push_back(choice);
    FightSteps steps(*catalog_, state_, events_, shuffles_);
    switch (choice.kind)
    {
    case ChoiceKind::EndTurn:
        steps.endTurn();
        break;
    case ChoiceKind::Play:
        steps.play(choice);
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

    for (std::size_t place = 0; place < state_.enemies.size(); ++place)
    {
        const Enemy& enemy = state_.enemies[place];
        view.enemies.push_back(
            EnemyView{enemy.id, enemy.health, enemy.maxHealth, enemy.guard,
                      seenIntention(static_cast<int>(place))});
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
    const Enemy& seen = state_.enemies[static_cast<std::size_t>(enemy)];
    const Visibility lamp = visibility();
    if (seen.health <= 0 || lamp == Visibility::Dark)
    {
        return Intention{};
    }
    const MoveDef* move = nextMove(seen, *catalog_);
    if (move == nullptr)
    {
        return Intention{};
    }

    Intention intention;
    intention.kind = move->kind;
    if (lamp == Visibility::Bright)
    {
        intention.amount = numberOf(*move);
    }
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
    if (setup.light < 0 || setup.light > MAX_LIGHT)
    {
        return "The setup starts the Light at " +
               std::to_string(setup.light) + ", outside 0 to " +
               std::to_string(MAX_LIGHT);
    }
    return "";
}

}
