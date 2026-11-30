#include "EventText.h"
#include <cstddef>   // std::size_t, for places in the fight and in a list

namespace game
{

namespace
{

// A card's name, or its id if the catalog doesn't have it
std::string cardName(const rules::Card& card, const rules::Catalog& catalog)
{
    const rules::CardDef* def = catalog.findCard(card.id);
    return def != nullptr ? def->name : card.id;
}

// The definition of the enemy at this place, or nullptr if there's no
// enemy there or the catalog doesn't have it
const rules::EnemyDef* enemyAt(int who, const rules::FightView& view,
                               const rules::Catalog& catalog)
{
    if (who < 0 || who >= static_cast<int>(view.enemies.size()))
    {
        return nullptr;
    }
    return catalog.findEnemy(view.enemies[static_cast<std::size_t>(who)].id);
}

// The name of the enemy at this place, or what it can be called if the
// catalog doesn't have it
std::string enemyName(int who, const rules::FightView& view,
                      const rules::Catalog& catalog)
{
    const rules::EnemyDef* def = enemyAt(who, view, catalog);
    if (def != nullptr)
    {
        return def->name;
    }
    if (who >= 0 && who < static_cast<int>(view.enemies.size()))
    {
        return view.enemies[static_cast<std::size_t>(who)].id;
    }
    return "Enemy " + std::to_string(who);
}

// The name of the move an EnemyMoved event names, which is its place in
// the enemy's moves, or "a move" if the catalog doesn't have it
std::string moveName(const rules::Event& event, const rules::FightView& view,
                     const rules::Catalog& catalog)
{
    const rules::EnemyDef* def = enemyAt(event.who, view, catalog);
    if (def == nullptr || event.amount < 0 ||
        event.amount >= static_cast<int>(def->moves.size()))
    {
        return "a move";
    }
    return def->moves[static_cast<std::size_t>(event.amount)].name;
}

// What a hit took, such as "5 health", "2 Guard" or "3 health and 2 Guard"
std::string lossText(const rules::Event& event)
{
    const std::string health = std::to_string(event.amount) + " health";
    const std::string guard = std::to_string(event.blocked) + " Guard";
    if (event.blocked == 0)
    {
        return health;
    }
    if (event.amount == 0)
    {
        return guard;
    }
    return health + " and " + guard;
}

// "1 card", or how many cards there are, such as "5 cards"
std::string cardsText(int count)
{
    return std::to_string(count) + (count == 1 ? " card" : " cards");
}

}

std::string eventText(const rules::Event& event, const rules::FightView& view,
                      const rules::Catalog& catalog)
{
    using rules::EventKind;
    const bool you = event.who == rules::HERO;
    const std::string amount = std::to_string(event.amount);

    // The enemy the event is about, as the start of a sentence
    const std::string enemy =
        you ? "" : "The " + enemyName(event.who, view, catalog);

    switch (event.kind)
    {
    case EventKind::FightStarted:
        return "The fight begins";
    case EventKind::TurnStarted:
        return "Turn " + amount + " begins";
    case EventKind::TurnEnded:
        return "You end your turn";
    case EventKind::Drew:
        return "You draw " + cardName(event.card, catalog);
    case EventKind::Played:
        if (you)
        {
            return "You play " + cardName(event.card, catalog);
        }
        return "You play " + cardName(event.card, catalog) + " at the " +
               enemyName(event.who, view, catalog);
    case EventKind::Discarded:
        return cardName(event.card, catalog) + " goes on the discard pile";
    case EventKind::DrawPileRefilled:
        return "The discard pile becomes the draw pile: " +
               cardsText(event.amount);
    case EventKind::Shuffled:
        return "The draw pile is shuffled: " + cardsText(event.amount);
    case EventKind::StaminaChanged:
        if (event.amount > 0)
        {
            return "You gain " + amount + " Stamina";
        }
        return "You lose " + std::to_string(-event.amount) + " Stamina";
    case EventKind::LightChanged:
        if (event.amount > 0)
        {
            return "The Light rises by " + amount;
        }
        return "The Light drops by " + std::to_string(-event.amount);
    case EventKind::GuardGained:
        return you ? "You gain " + amount + " Guard"
                   : enemy + " gains " + amount + " Guard";
    case EventKind::GuardLost:
        return you ? "Your " + amount + " Guard is lost"
                   : enemy + "'s " + amount + " Guard is lost";
    case EventKind::Damaged:
        return you ? "You lose " + lossText(event)
                   : enemy + " loses " + lossText(event);
    case EventKind::Died:
        return enemy + " dies";
    case EventKind::EnemyMoved:
        return enemy + " uses " + moveName(event, view, catalog);
    case EventKind::FightWon:
        return "You win the fight";
    case EventKind::FightLost:
        return "You fall, and lose the fight";
    }
    return "Something happened";
}

}
