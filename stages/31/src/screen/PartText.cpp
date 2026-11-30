// How the screens name statuses, an intention's parts and each hit's and
// Guard's number in words, as PartText.h says.
#include "PartText.h"
#include <cstddef>   // std::size_t, for places in lists
#include <iterator>  // std::size, for how many statuses have names
#include "words/Words.h"
#include "rules/Enemy.h"
#include "rules/Part.h"

namespace screen
{

namespace
{

// The statuses' names, as they're shown, in the order of rules::STATUSES
const char* const STATUS_WORDS[] = {"Might", "Footing", "Bleed", "Shaken",
                                    "Exposed"};

// Who a sentence of the log is about, in the words each place in it needs
struct Subject
{
    std::string full;         // at a sentence's start: "You", "It" for the
                              // enemy the number came from, or another
                              // enemy's name, as in "The left Drip Bat"
    std::string pronoun;      // after "and": "you" or "it"
    std::string possessive;   // at a sentence's start: "Your", "Its" or
                              // "The left Drip Bat's"
    std::string last;         // "your last" or "its last"
    bool you = true;          // whether it's the hero, which says "lose"
                              // where an enemy "loses"
};

// A whole number without its sign
int sizeOf(int number)
{
    return number < 0 ? -number : number;
}

// The name of the card or the find with this id, from the catalog: one of
// the hero's finds, when the hero has one with this id, or else a card, or
// a find, or the id itself when the catalog has neither. A card and a find
// may share an id, and then the hero's find is taken
std::string thingName(const std::string& id, const rules::FightView& view,
                      const rules::Catalog& catalog)
{
    const rules::FindDef* find = catalog.findFind(id);
    for (const rules::Find& had : view.finds)
    {
        if (had.id == id && find != nullptr)
        {
            return find->name;
        }
    }
    const rules::CardDef* card = catalog.findCard(id);
    if (card != nullptr)
    {
        return card->name;
    }
    return find != nullptr ? find->name : id;
}

// The name of the move with this id of the enemy with this id, from the
// catalog, or the move's id itself when the catalog doesn't have it
std::string moveNameOf(const std::string& enemy, const std::string& id,
                       const rules::Catalog& catalog)
{
    const rules::EnemyDef* def = catalog.findEnemy(enemy);
    const rules::MoveDef* move = def != nullptr ? def->findMove(id) : nullptr;
    return move != nullptr ? move->name : id;
}

// The name of the move with this id of the enemy at this place, from the
// catalog, or the id itself when there's no enemy there
std::string moveName(int place, const std::string& id,
                     const rules::FightView& view,
                     const rules::Catalog& catalog)
{
    if (place < 0 || place >= static_cast<int>(view.enemies.size()))
    {
        return id;
    }
    return moveNameOf(view.enemies[static_cast<std::size_t>(place)].id, id,
                      catalog);
}

// Whether these are a Bleed's parts: its one Status part, for Bleed, since
// a hit's start with their Base part
bool isBleed(const std::vector<rules::Part>& parts)
{
    return parts.size() == 1 && parts[0].kind == rules::PartKind::Status &&
           parts[0].status == rules::Status::Bleed;
}

// Whether these are the cold's parts: its one Cold part, from Chapter 27's
// first balance round
bool isCold(const std::vector<rules::Part>& parts)
{
    return parts.size() == 1 && parts[0].kind == rules::PartKind::Cold;
}

// Where an event's number came from, at the start of a sentence: "Your Pick
// Swing", "The Pale Crawler's Bite", "Your Bleed", "The cold", or for an
// enemy's own trigger, which has no id, the enemy, as in "The Bramble"
std::string sourceText(const rules::Event& event,
                       const rules::FightView& view,
                       const rules::Catalog& catalog)
{
    if (isCold(event.parts))
    {
        return "The cold";
    }
    const bool bleed = isBleed(event.parts);
    if (event.by == rules::HERO)
    {
        if (bleed)
        {
            return "Your Bleed";
        }
        return event.id.empty() ? "You"
                                : "Your " + thingName(event.id, view, catalog);
    }
    const std::string enemy =
        words::theEnemy(view, event.by, catalog, true);
    if (bleed)
    {
        return enemy + "'s Bleed";
    }
    if (event.id.empty())
    {
        return enemy;
    }
    return enemy + "'s " + moveName(event.by, event.id, view, catalog);
}

// A part after a number's first, as the log says it, such as "plus 2
// Might", "minus 2 Shaken", "plus 2 in the Dark" or "plus 2 from Night
// Eyes". A Floor part is said apart, by breakdownText()
std::string partPhrase(const rules::Part& part, const rules::FightView& view,
                       const rules::Catalog& catalog)
{
    const std::string amount = (part.amount < 0 ? "minus " : "plus ") +
                               std::to_string(sizeOf(part.amount));
    switch (part.kind)
    {
    case rules::PartKind::Status:
        return amount + " " + statusWord(part.status);
    case rules::PartKind::Dark:
        return amount + " in the Dark";
    case rules::PartKind::Perk:
        return amount + " from " + thingName(part.id, view, catalog);
    default:
        return amount;
    }
}

// A number's parts as the log says them: the first part's amount, then
// each other part, and when there's more than one, what they make, as in
// "3, plus 2 Might, makes 5". With a Floor part, they make less than 0,
// which the log says a hit never deals, as in "1, minus 2 Shaken, makes
// -1, but a hit never deals less than 0"
std::string breakdownText(const std::vector<rules::Part>& parts,
                          const rules::FightView& view,
                          const rules::Catalog& catalog)
{
    if (parts.empty())
    {
        return "0";
    }
    std::string text = std::to_string(parts[0].amount);
    int made = parts[0].amount;
    bool floored = false;
    for (std::size_t place = 1; place < parts.size(); ++place)
    {
        if (parts[place].kind == rules::PartKind::Floor)
        {
            floored = true;
            continue;
        }
        text += ", " + partPhrase(parts[place], view, catalog);
        made += parts[place].amount;
    }
    if (parts.size() > 1)
    {
        text += ", makes " + std::to_string(made);
    }
    if (floored)
    {
        text += ", but a hit never deals less than 0";
    }
    return text;
}

// Who an event is about, in the words of a sentence about it: the hero, the
// enemy its number came from, as "it", or another enemy, by name
Subject subjectOf(const rules::Event& event, const rules::FightView& view,
                  const rules::Catalog& catalog)
{
    if (event.who == rules::HERO)
    {
        return Subject{"You", "you", "Your", "your last", true};
    }
    if (event.who == event.by)
    {
        return Subject{"It", "it", "Its", "its last", false};
    }
    const std::string name =
        words::theEnemy(view, event.who, catalog, true);
    return Subject{name, "it", name + "'s", "its last", false};
}

// What a hit or a Bleed took, as the log says it after its parts, which add
// up to this total: what Guard stopped, and the health lost, as in "Your
// Guard stops 4, and you lose 1.", "The Pale Crawler loses 5.", "Its Guard
// stops all 6." or "The Husk loses its last 3." Saved is whether a find
// kept the hero at 1
std::string lossText(const rules::Event& event, int total, bool saved,
                     const Subject& who)
{
    const int blocked = event.blocked;
    const int lost = event.amount;
    const int past = total - blocked;   // what got past Guard
    const std::string lose = who.you ? " lose " : " loses ";
    if (total <= 0)
    {
        return who.full + lose + "nothing.";
    }

    // What health took, after whoever lost it: all that got past Guard, or
    // only the last of it, or all but 1, when a find kept the hero at 1
    const auto health = [&](const std::string& subject)
    {
        const std::string count =
            lost == 0 ? std::string("nothing") : std::to_string(lost);
        if (saved)
        {
            return subject + " would lose your last " +
                   std::to_string(lost + 1) +
                   ", but you're kept at 1, so you lose " + count;
        }
        if (lost < past)
        {
            return subject + lose + who.last + " " + count;
        }
        return subject + lose + count;
    };
    const std::string stopped = std::to_string(blocked);
    if (blocked > 0 && past > 0)
    {
        return who.possessive + " Guard stops " + stopped + ", and " +
               health(who.pronoun) + ".";
    }
    if (blocked > 0)
    {
        return who.possessive + " Guard stops all " + stopped + ".";
    }
    return health(who.full) + ".";
}

}

std::string statusWord(rules::Status status)
{
    const auto place = static_cast<std::size_t>(status);
    return place < std::size(STATUS_WORDS) ? STATUS_WORDS[place]
                                           : "a status";
}

std::vector<std::string> statusItems(const rules::StatusPoints& points)
{
    std::vector<std::string> items;
    for (const rules::Status status : rules::STATUSES)
    {
        if (points[status] != 0)
        {
            items.push_back(statusWord(status) + " " +
                            std::to_string(points[status]));
        }
    }
    return items;
}

std::vector<std::string> intentionParts(const rules::EnemyView& enemy,
                                        const rules::FightView& view,
                                        const rules::Catalog& catalog)
{
    // The View names the move where the lamp shows it in full, and the
    // catalog says what it's called
    const rules::Intention& intention = enemy.intention;
    const std::string name =
        intention.move.empty()
            ? ""
            : moveNameOf(enemy.id, intention.move, catalog);
    if (!intention.amount.has_value() || intention.parts.empty())
    {
        if (name.empty())
        {
            return {};
        }
        return {name};
    }
    if (intention.parts.size() == 1 && name.empty())
    {
        return {};   // it would only say the number again
    }

    const std::vector<rules::Part>& parts = intention.parts;
    std::vector<std::string> items = {(name.empty() ? "" : name + " ") +
                                      std::to_string(parts[0].amount)};
    bool floored = false;
    for (std::size_t place = 1; place < parts.size(); ++place)
    {
        const rules::Part& part = parts[place];
        std::string what = "Dark";
        if (part.kind == rules::PartKind::Floor)
        {
            floored = true;
            continue;
        }
        if (part.kind == rules::PartKind::Status)
        {
            what = statusWord(part.status);
        }
        else if (part.kind == rules::PartKind::Perk)
        {
            what = thingName(part.id, view, catalog);
        }
        items.push_back((part.amount < 0 ? "- " : "+ ") + what + " " +
                        std::to_string(sizeOf(part.amount)));
    }
    if (floored)
    {
        items.back() += ",";
        items.push_back("never below 0");
    }
    return items;
}

std::string explainedText(const rules::Event& event, bool saved,
                          const rules::FightView& view,
                          const rules::Catalog& catalog)
{
    int total = 0;
    for (const rules::Part& part : event.parts)
    {
        total += part.amount;
    }
    const Subject who = subjectOf(event, view, catalog);
    const std::string start = sourceText(event, view, catalog) + ": " +
                              breakdownText(event.parts, view, catalog) +
                              ". ";
    if (event.kind == rules::EventKind::GuardGained)
    {
        return start + who.full + (who.you ? " gain " : " gains ") +
               std::to_string(total) + " Guard.";
    }
    return start + lossText(event, total, saved, who);
}

}
