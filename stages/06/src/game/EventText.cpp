#include "EventText.h"
#include <cstddef>   // std::size_t, for an enemy's place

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

// The name of the enemy at this place, or its id if the catalog doesn't
// have it
std::string enemyName(int who, const rules::FightState& state,
                      const rules::Catalog& catalog)
{
    if (who < 0 || who >= static_cast<int>(state.enemies.size()))
    {
        return "Enemy " + std::to_string(who);
    }
    const rules::Enemy& enemy = state.enemies[static_cast<std::size_t>(who)];
    const rules::EnemyDef* def = catalog.findEnemy(enemy.id);
    return def != nullptr ? def->name : enemy.id;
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

}

std::string eventText(const rules::Event& event,
                      const rules::FightState& state,
                      const rules::Catalog& catalog)
{
    using rules::EventKind;
    const bool you = event.who == rules::HERO;
    const std::string amount = std::to_string(event.amount);

    // The enemy the event is about, as the start of a sentence
    const std::string enemy =
        you ? "" : "The " + enemyName(event.who, state, catalog);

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
               enemyName(event.who, state, catalog);
    case EventKind::Discarded:
        return cardName(event.card, catalog) + " goes on the discard pile";
    case EventKind::DrawPileRefilled:
        return "The discard pile becomes the draw pile: " + amount +
               (event.amount == 1 ? " card" : " cards");
    case EventKind::StaminaChanged:
        if (event.amount > 0)
        {
            return "You gain " + amount + " Stamina";
        }
        return "You lose " + std::to_string(-event.amount) + " Stamina";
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
        return you ? "You fall" : enemy + " dies";
    case EventKind::FightWon:
        return "You win the fight";
    }
    return "Something happened";
}

}
