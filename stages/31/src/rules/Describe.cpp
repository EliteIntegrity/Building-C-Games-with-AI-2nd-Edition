// A fight as text: FightState::describe(), and the events as hash() reads
// them. Each writes Chapter 11's things only when there are some, so a
// fight with none of them is written just as it was before them. In the
// same way, an enemy's plan is written only while it has one, and its
// rules used only once one has acted, so a fight that's over with every
// enemy dead is written as it was before Chapter 12. From Chapter 14, each
// event as a line too, with its parts, for the runner and the dev screen
#include "Describe.h"
#include <cstddef>   // std::size_t, for places in the fight and widths
#include "Fight.h"

namespace rules
{

namespace
{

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

// A pile, the hand or the Gear in play, as describe() writes it: its name,
// how many cards it holds, and each card's id and number, in order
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

// The name of a status, as describe() and the events' text write it
std::string statusName(Status status)
{
    switch (status)
    {
    case Status::Might:
        return "might";
    case Status::Footing:
        return "footing";
    case Status::Bleed:
        return "bleed";
    case Status::Shaken:
        return "shaken";
    case Status::Exposed:
        return "exposed";
    }
    return "status " + std::to_string(static_cast<int>(status));
}

// Someone's statuses, as describe() adds them to their line: nothing when
// they have none, and otherwise every status's points, in order
std::string statusesText(const StatusPoints& points)
{
    if (points == StatusPoints{})
    {
        return "";
    }
    std::string text = ", statuses";
    for (const Status status : STATUSES)
    {
        text += " " + statusName(status) + " " +
                std::to_string(points[status]);
    }
    return text;
}

// What an enemy has planned and which of its rules have acted, as
// describe() adds them to its line: its plan only while it has one, and the
// places of its rules used, in the order they acted, only once one has
std::string plansText(const Enemy& enemy)
{
    std::string text;
    if (!enemy.planned.empty())
    {
        text += ", planned " + quoted(enemy.planned);
    }
    if (!enemy.rulesUsed.empty())
    {
        text += ", rules used";
        for (const int rule : enemy.rulesUsed)
        {
            text += " " + std::to_string(rule);
        }
    }
    return text;
}

// The hero's finds, as describe() writes them: each one's id, and whether
// it's broken, in order
std::string findsText(const std::vector<Find>& finds)
{
    std::string text = "finds (" + std::to_string(finds.size()) + "):";
    for (const Find& find : finds)
    {
        text += " " + quoted(find.id) + (find.broken ? " broken" : " whole");
    }
    return text + "\n";
}

// The name of an event's kind, as the events' text writes it, so new kinds
// added anywhere in the list leave the old names as they were. A kind
// missing here is written as its number, so it's still told apart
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
    case EventKind::UsedUp:
        return "UsedUp";
    case EventKind::PutInPlay:
        return "PutInPlay";
    case EventKind::CardAdded:
        return "CardAdded";
    case EventKind::Healed:
        return "Healed";
    case EventKind::StatusChanged:
        return "StatusChanged";
    case EventKind::FindWoke:
        return "FindWoke";
    case EventKind::FindBroke:
        return "FindBroke";
    case EventKind::Arrived:
        return "Arrived";
    case EventKind::HealthSet:
        return "HealthSet";
    case EventKind::RunStarted:
        return "RunStarted";
    case EventKind::Moved:
        return "Moved";
    case EventKind::SilverChanged:
        return "SilverChanged";
    case EventKind::FindGained:
        return "FindGained";
    case EventKind::CardGained:
        return "CardGained";
    case EventKind::CardLeftBehind:
        return "CardLeftBehind";
    case EventKind::CardMended:
        return "CardMended";
    case EventKind::HealthChanged:
        return "HealthChanged";
    case EventKind::LampChanged:
        return "LampChanged";
    case EventKind::CardsOffered:
        return "CardsOffered";
    case EventKind::Discovered:
        return "Discovered";
    case EventKind::RunWon:
        return "RunWon";
    case EventKind::RunLost:
        return "RunLost";
    case EventKind::CardPacked:
        return "CardPacked";
    }
    return "kind " + std::to_string(static_cast<int>(kind));
}

// The name of a kind of part, as partsLine() writes it
std::string partKindName(PartKind kind)
{
    switch (kind)
    {
    case PartKind::Base:
        return "base";
    case PartKind::Status:
        return "status";
    case PartKind::Dark:
        return "dark";
    case PartKind::Perk:
        return "perk";
    case PartKind::Cold:
        return "cold";
    case PartKind::Floor:
        return "floor";
    }
    return "part " + std::to_string(static_cast<int>(kind));
}

// Who an event is about, or who acted, as eventLine() writes it: the hero,
// or an enemy by its place
std::string whoName(int who)
{
    return who == HERO ? "hero" : "enemy " + std::to_string(who);
}

// Text with spaces after it, to make it this many characters long, if it's
// shorter, so the lines' fields start in the same columns
std::string padded(std::string text, std::size_t width)
{
    if (text.size() < width)
    {
        text.append(width - text.size(), ' ');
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
            ", stamina " + std::to_string(stamina) +
            statusesText(statuses) + "\n";
    text += "light " + std::to_string(light) + "\n";

    text += "enemies (" + std::to_string(enemies.size()) + "):\n";
    for (std::size_t place = 0; place < enemies.size(); ++place)
    {
        const Enemy& enemy = enemies[place];
        text += "  " + std::to_string(place) + ": " + quoted(enemy.id) +
                ", health " + std::to_string(enemy.health) + "/" +
                std::to_string(enemy.maxHealth) + ", guard " +
                std::to_string(enemy.guard) + ", pattern place " +
                std::to_string(enemy.patternPlace) +
                statusesText(enemy.statuses) + plansText(enemy) + "\n";
    }

    text += pileText("draw pile", drawPile);
    text += pileText("hand", hand);
    text += pileText("discard pile", discardPile);

    // Chapter 11's piles and finds, only when they hold something
    if (!usedUpPile.empty())
    {
        text += pileText("used-up pile", usedUpPile);
    }
    if (!inPlay.empty())
    {
        text += pileText("in play", inPlay);
    }
    if (!finds.empty())
    {
        text += findsText(finds);
    }

    // From Chapter 31, the supplies' numbers, only when there are some
    if (!supplies.empty())
    {
        text += "supplies (" + std::to_string(supplies.size()) + "):";
        for (const int number : supplies)
        {
            text += " #" + std::to_string(number);
        }
        text += "\n";
    }

    // The streams are made from the seed, so the seed and how many numbers
    // each has used say all there is to say about them
    text += "seed " + std::to_string(seed) + ", shuffles used " +
            std::to_string(shuffleStream.used()) + ", fights used " +
            std::to_string(fightStream.used()) + "\n";
    return text;
}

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
                std::to_string(event.card.number);

        // An event's status and pile, for the events that carry them, or
        // any other that doesn't have them as they start
        if (event.kind == EventKind::StatusChanged ||
            event.status != Status::Might)
        {
            text += ", status " + statusName(event.status);
        }
        if (event.kind == EventKind::CardAdded || event.pile != Pile::Hand)
        {
            text += std::string(", pile ") +
                    (event.pile == Pile::Hand ? "hand" : "discard pile");
        }
        text += "\n";
    }
    return text;
}

std::string eventLine(const Event& event)
{
    std::string line = padded(kindName(event.kind), 16) + " who=" +
                       padded(whoName(event.who), 8) +
                       " amount=" + std::to_string(event.amount);
    if (event.kind == EventKind::Damaged)
    {
        line += " blocked=" + std::to_string(event.blocked);
    }
    if (event.card.number >= 0)
    {
        line += " card=" + event.card.id + "#" +
                std::to_string(event.card.number);
    }
    if (event.kind == EventKind::StatusChanged)
    {
        line += " status=" + statusName(event.status);
    }
    if (event.kind == EventKind::CardAdded)
    {
        line += std::string(" pile=") +
                (event.pile == Pile::Hand ? "hand" : "discard_pile");
    }

    // From Chapter 16, the id a run's own event names, when it names one
    if (event.kind >= EventKind::RunStarted && !event.id.empty())
    {
        line += " id=" + event.id;
    }

    // Where a hit's or a Guard's number came from, and what it's made of
    if (event.kind == EventKind::Damaged ||
        event.kind == EventKind::GuardGained)
    {
        line += " by=" + whoName(event.by);
        if (!event.id.empty())
        {
            line += " id=" + event.id;
        }
        line += " parts=[" + partsLine(event.parts) + "]";
    }
    return line;
}

std::string partsLine(const std::vector<Part>& parts)
{
    std::string text;
    for (const Part& part : parts)
    {
        std::string word = part.kind == PartKind::Status
                               ? statusName(part.status)
                               : partKindName(part.kind);
        if (part.kind == PartKind::Perk)
        {
            word += " " + part.id;
        }
        text += (text.empty() ? "" : ", ") + word + " " +
                std::to_string(part.amount);
    }
    return text;
}

}
