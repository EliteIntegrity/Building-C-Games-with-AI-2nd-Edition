#include "Fight.h"
#include <algorithm>   // std::min and std::max, for what a hit takes
#include <cassert>     // assert, for what the constructor requires
#include <cstddef>     // std::size_t, for places in the fight

namespace rules
{

namespace
{

// The Guard of the hero, or of the enemy at this place
int& guardOf(FightState& state, int who)
{
    if (who == HERO)
    {
        return state.guard;
    }
    return state.enemies[static_cast<std::size_t>(who)].guard;
}

// The health of the hero, or of the enemy at this place
int& healthOf(FightState& state, int who)
{
    if (who == HERO)
    {
        return state.health;
    }
    return state.enemies[static_cast<std::size_t>(who)].health;
}

// How many of the enemies are still alive
int livingEnemies(const FightState& state)
{
    int living = 0;
    for (const Enemy& enemy : state.enemies)
    {
        if (enemy.health > 0)
        {
            ++living;
        }
    }
    return living;
}

// Changes the hero's Stamina by this much, with an event unless it's by 0
void changeStamina(FightState& state, int change, std::vector<Event>& events)
{
    if (change == 0)
    {
        return;
    }
    state.stamina += change;
    events.push_back(Event{EventKind::StaminaChanged, HERO, change});
}

// Gives the hero, or the enemy at this place, this much Guard, with an
// event. An amount below 1 gives nothing
void gainGuard(FightState& state, int who, int amount,
               std::vector<Event>& events)
{
    if (amount <= 0)
    {
        return;
    }
    guardOf(state, who) += amount;
    events.push_back(Event{EventKind::GuardGained, who, amount});
}

// Hits the hero, or the enemy at this place, for this much damage, never
// less than 0. Guard takes it first and then health, which never goes below
// 0, and an enemy left with none dies. (What happens when the hero has none
// is Chapter 7's.)
void hit(FightState& state, int who, int damage, std::vector<Event>& events)
{
    int& guard = guardOf(state, who);
    int& health = healthOf(state, who);
    const int dealt = std::max(damage, 0);
    const int blocked = std::min(guard, dealt);
    const int lost = std::min(health, dealt - blocked);
    guard -= blocked;
    health -= lost;
    events.push_back(Event{EventKind::Damaged, who, lost, blocked});
    if (who != HERO && health == 0)
    {
        events.push_back(Event{EventKind::Died, who});
    }
}

// Carries out one of a card's effects, once for each of its times, at the
// enemy at the chosen place or at the hero. Nothing lands on someone with no
// health left, so the hits left once the target is dead are lost
void carryOut(FightState& state, const Effect& effect, int chosen,
              std::vector<Event>& events)
{
    const int who = effect.target == Target::Chosen ? chosen : HERO;
    for (int done = 0; done < effect.times; ++done)
    {
        if (healthOf(state, who) == 0)
        {
            return;
        }
        switch (effect.kind)
        {
        case EffectKind::Damage:
            hit(state, who, effect.amount, events);
            break;
        case EffectKind::Guard:
            gainGuard(state, who, effect.amount, events);
            break;
        }
    }
}

// Draws the top card of the draw pile into the hand. When the draw pile is
// empty, the discard pile becomes the draw pile first, in the order its
// cards went there. Returns false, and draws nothing, when both are empty
bool drawCard(FightState& state, std::vector<Event>& events)
{
    if (state.drawPile.empty())
    {
        if (state.discardPile.empty())
        {
            return false;
        }
        // The draw pile is empty, so swapping them empties the discard pile
        const int refilled = static_cast<int>(state.discardPile.size());
        state.drawPile.swap(state.discardPile);
        events.push_back(Event{EventKind::DrawPileRefilled, HERO, refilled});
    }

    const Card card = state.drawPile.front();
    state.drawPile.erase(state.drawPile.begin());
    state.hand.push_back(card);
    events.push_back(Event{EventKind::Drew, HERO, 0, 0, card});
    return true;
}

// Starts the hero's next turn: its number goes up by 1, the hero's Guard is
// lost, the Stamina becomes STAMINA_PER_TURN, and HAND_SIZE cards are
// drawn, or as many as the piles hold
void startTurn(FightState& state, std::vector<Event>& events)
{
    ++state.turn;
    events.push_back(Event{EventKind::TurnStarted, HERO, state.turn});

    if (state.guard > 0)
    {
        events.push_back(Event{EventKind::GuardLost, HERO, state.guard});
        state.guard = 0;
    }
    changeStamina(state, STAMINA_PER_TURN - state.stamina, events);

    for (int drawn = 0; drawn < HAND_SIZE; ++drawn)
    {
        if (!drawCard(state, events))
        {
            break;
        }
    }
}

// Ends the hero's turn: the rest of the hand goes on the discard pile, in
// order, and the Stamina left unspent is lost. Then the next turn starts.
// Chapter 7 puts the enemies' turn in between
void endTurn(FightState& state, std::vector<Event>& events)
{
    events.push_back(Event{EventKind::TurnEnded, HERO, 0});
    for (const Card& card : state.hand)
    {
        state.discardPile.push_back(card);
        events.push_back(Event{EventKind::Discarded, HERO, 0, 0, card});
    }
    state.hand.clear();
    changeStamina(state, -state.stamina, events);
    startTurn(state, events);
}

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

// Plays a card, as canPlay() allowed: it leaves the hand, the hero pays for
// it, its effects are carried out in order, and it goes on the discard
// pile. If that kills the last enemy, the fight is won
void playCard(FightState& state, const Catalog& catalog, const Choice& choice,
              std::vector<Event>& events)
{
    const CardDef& def = *cardAt(state, catalog, choice.card);
    const auto place = state.hand.begin() + choice.card;
    const Card card = *place;
    const int target = needsTarget(def) ? choice.target : HERO;
    const bool enemiesLeft = livingEnemies(state) > 0;

    state.hand.erase(place);
    events.push_back(Event{EventKind::Played, target, 0, 0, card});
    changeStamina(state, -def.cost, events);
    for (const Effect& effect : def.effects)
    {
        carryOut(state, effect, target, events);
    }
    state.discardPile.push_back(card);
    events.push_back(Event{EventKind::Discarded, HERO, 0, 0, card});

    if (enemiesLeft && livingEnemies(state) == 0)
    {
        state.over = true;
        state.won = true;
        events.push_back(Event{EventKind::FightWon, HERO, 0});
    }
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

}

std::string FightState::describe() const
{
    std::string text = "turn " + std::to_string(turn) + ", over: " +
                       yesOrNo(over) + ", won: " + yesOrNo(won) + "\n";
    text += "hero: health " + std::to_string(health) + "/" +
            std::to_string(maxHealth) + ", guard " + std::to_string(guard) +
            ", stamina " + std::to_string(stamina) + "\n";

    text += "enemies (" + std::to_string(enemies.size()) + "):\n";
    for (std::size_t place = 0; place < enemies.size(); ++place)
    {
        const Enemy& enemy = enemies[place];
        text += "  " + std::to_string(place) + ": " + quoted(enemy.id) +
                ", health " + std::to_string(enemy.health) + "/" +
                std::to_string(enemy.maxHealth) + ", guard " +
                std::to_string(enemy.guard) + "\n";
    }

    text += pileText("draw pile", drawPile);
    text += pileText("hand", hand);
    text += pileText("discard pile", discardPile);
    return text;
}

Fight::Fight(const Catalog& catalog, const FightSetup& setup)
    : catalog_(&catalog)
{
    state_.health = setup.health;
    state_.maxHealth = setup.maxHealth;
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

    events_.push_back(Event{EventKind::FightStarted, HERO, 0});
    startTurn(state_, events_);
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
    switch (choice.kind)
    {
    case ChoiceKind::EndTurn:
        endTurn(state_, events_);
        break;
    case ChoiceKind::Play:
        playCard(state_, *catalog_, choice, events_);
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
    return "";
}

}
