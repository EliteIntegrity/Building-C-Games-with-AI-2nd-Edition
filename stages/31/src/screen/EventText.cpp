// How eventText() says each event in words, with the names from the
// catalog, as EventText.h says.
#include "EventText.h"
#include <cstddef>   // std::size_t, for places in the fight and in a list
#include "PartText.h"
#include "words/Words.h"

namespace screen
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

// The name of the find at this place in your finds, from the catalog, or
// "find" if there's none there
std::string findName(int place, const rules::FightView& view,
                     const rules::Catalog& catalog)
{
    if (place < 0 || place >= static_cast<int>(view.finds.size()))
    {
        return "find";
    }
    const std::string& id = view.finds[static_cast<std::size_t>(place)].id;
    const rules::FindDef* def = catalog.findFind(id);
    return def != nullptr ? def->name : id;
}

// What one of Chapter 11's events, or Chapter 14's HealthSet, says, such as
// "Lamp Oil is used up" or "The left Drip Bat gains 2 Might". You is whether
// it's about you, and enemy is the enemy it's about, as the start of a
// sentence
std::string newEventText(const rules::Event& event, bool you,
                         const std::string& enemy,
                         const rules::FightView& view,
                         const rules::Catalog& catalog)
{
    using rules::EventKind;
    const std::string amount = std::to_string(event.amount);
    const std::string card = cardName(event.card, catalog);
    switch (event.kind)
    {
    case EventKind::UsedUp:
        return card + " is used up";
    case EventKind::PutInPlay:
        return card + " goes in play";
    case EventKind::CardAdded:
        return card + (event.pile == rules::Pile::Hand
                           ? " is added to your hand"
                           : " is added to your discard pile");
    case EventKind::Healed:
        return you ? "You heal " + amount + " health"
                   : enemy + " heals " + amount + " health";
    case EventKind::StatusChanged:
    {
        const std::string status = statusWord(event.status);
        const bool gained = event.amount > 0;
        const std::string points =
            std::to_string(gained ? event.amount : -event.amount);
        if (you)
        {
            return (gained ? "You gain " : "You lose ") + points + " " +
                   status;
        }
        return enemy + (gained ? " gains " : " loses ") + points + " " +
               status;
    }
    case EventKind::FindWoke:
        return "Your " + findName(event.amount, view, catalog) +
               " takes effect";
    case EventKind::FindBroke:
        return "Your " + findName(event.amount, view, catalog) + " breaks";
    case EventKind::HealthSet:
        // Only the dev screen sets someone's health, with a SetHealth
        if (you)
        {
            return "The dev screen sets your health to " + amount;
        }
        return "The dev screen sets " +
               words::theEnemy(view, event.who, catalog) + "'s health to " +
               amount;
    default:
        return "Something happened";
    }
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
        you ? "" : words::theEnemy(view, event.who, catalog, true);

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
        return "You play " + cardName(event.card, catalog) + " at " +
               words::theEnemy(view, event.who, catalog);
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
        // From Chapter 28, what changed the Light, and why, in the words
        // part's words, as docs/WORDS.md says
        return words::lightChangeWords(event, view, catalog);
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
    case EventKind::Arrived:
        return enemy + " arrives, with " + amount + " health";
    case EventKind::UsedUp:
    case EventKind::PutInPlay:
    case EventKind::CardAdded:
    case EventKind::Healed:
    case EventKind::StatusChanged:
    case EventKind::FindWoke:
    case EventKind::FindBroke:
    case EventKind::HealthSet:
        return newEventText(event, you, enemy, view, catalog);

    // From Chapter 25, a run's events, named so that every kind is, as
    // docs/SAME.md says: no fight has one
    case EventKind::RunStarted:
    case EventKind::Moved:
    case EventKind::SilverChanged:
    case EventKind::FindGained:
    case EventKind::CardGained:
    case EventKind::CardLeftBehind:
    case EventKind::CardMended:
    case EventKind::HealthChanged:
    case EventKind::LampChanged:
    case EventKind::CardsOffered:
    case EventKind::Discovered:
    case EventKind::RunWon:
    case EventKind::RunLost:
    case EventKind::CardPacked:
        break;
    }
    return "Something happened";
}

}
