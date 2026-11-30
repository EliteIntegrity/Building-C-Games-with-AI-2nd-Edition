// The words the show command gives each thing, as ShowWords.h says, made
// as the screens make theirs.
#include "ShowWords.h"
#include <cstddef>   // std::size_t, for places in the fight
#include <vector>    // std::vector, for an intention's parts
#include "rules/Effect.h"
#include "rules/Enemy.h"
#include "rules/Fight.h"
#include "rules/Map.h"
#include "rules/Part.h"

namespace runner
{

namespace
{

// The word a name may bring with it, with its space, as The Unlit's does
const std::string THE = "The ";

// The statuses' names, as the screens show them, in the order of
// rules::STATUSES
const char* const STATUS_WORDS[] = {"Might", "Footing", "Bleed", "Shaken",
                                    "Exposed"};

// Whether a name brings its own "The"
bool hasThe(const std::string& name)
{
    return name.size() > THE.size() && name.compare(0, THE.size(), THE) == 0;
}

// The text with a capital at its start, as a sentence starts
std::string capitalized(std::string text)
{
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
    {
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    }
    return text;
}

// How many times, in words, as in "twice"
std::string timesWord(int times)
{
    return times == 2 ? "twice" : std::to_string(times) + " times";
}

// A status's name, such as "Might"
std::string statusWord(rules::Status status)
{
    return STATUS_WORDS[static_cast<std::size_t>(status)];
}

// The name of the move with this id of the enemy with this id, or "" if
// the catalog hasn't it
std::string moveName(const rules::Catalog& catalog, const std::string& enemy,
                     const std::string& move)
{
    const rules::EnemyDef* def = catalog.findEnemy(enemy);
    const rules::MoveDef* found =
        def != nullptr ? def->findMove(move) : nullptr;
    return found != nullptr ? found->name : "";
}

// The name of the card or the find with this id: one of the hero's finds,
// when the hero has one with it, or else a card, or a find, or the id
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

// The parts of an enemy's intention's number, a piece each, such as
// "Swoop 3" and "+ Might 2", as screen::intentionParts() gives them
std::vector<std::string> intentionParts(const rules::EnemyView& enemy,
                                        const rules::FightView& view,
                                        const rules::Catalog& catalog)
{
    const rules::Intention& intention = enemy.intention;
    std::string name;
    if (!intention.move.empty())
    {
        name = moveName(catalog, enemy.id, intention.move);
        name = name.empty() ? intention.move : name;
    }
    if (!intention.amount.has_value() || intention.parts.empty())
    {
        return name.empty() ? std::vector<std::string>{}
                            : std::vector<std::string>{name};
    }
    const std::vector<rules::Part>& parts = intention.parts;
    if (parts.size() == 1 && name.empty())
    {
        return {};
    }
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
        const int size = part.amount < 0 ? -part.amount : part.amount;
        items.push_back((part.amount < 0 ? "- " : "+ ") + what + " " +
                        std::to_string(size));
    }
    if (floored)
    {
        items.back() += ",";
        items.push_back("never below 0");
    }
    return items;
}

// What a known move will do, after its enemy's name and the move's
std::string moveWords(const rules::Intention& intention)
{
    switch (*intention.kind)
    {
    case rules::MoveKind::Attack:
    {
        std::string text =
            " will hit you for " + std::to_string(*intention.amount);
        if (intention.hits.has_value() && *intention.hits > 1)
        {
            text += ", " + timesWord(*intention.hits);
        }
        return text + ". Your Guard takes it first.";
    }
    case rules::MoveKind::Guard:
        return " will give it " + std::to_string(*intention.amount) +
               " Guard, which takes damage before its health does.";
    case rules::MoveKind::Trick:
        return " is a trick: it neither attacks nor guards.";
    }
    return "";
}

}

std::string enemyName(const rules::FightView& view, int place,
                      const rules::Catalog& catalog)
{
    if (place < 0 || place >= static_cast<int>(view.enemies.size()))
    {
        return "Enemy " + std::to_string(place);
    }
    const std::string& id = view.enemies[static_cast<std::size_t>(place)].id;
    const rules::EnemyDef* def = catalog.findEnemy(id);
    const std::string name = def != nullptr ? def->name : id;
    int alike = 0;
    int before = 0;
    for (std::size_t other = 0; other < view.enemies.size(); ++other)
    {
        if (view.enemies[other].id == id)
        {
            ++alike;
            before += static_cast<int>(other) < place ? 1 : 0;
        }
    }
    if (alike == 1)
    {
        return name;
    }
    const std::string bare = hasThe(name) ? name.substr(THE.size()) : name;
    if (alike == 2)
    {
        return (before == 0 ? "left " : "right ") + bare;
    }
    return bare + " " + std::to_string(before + 1);
}

std::string theEnemy(const rules::FightView& view, int place,
                     const rules::Catalog& catalog, bool startsSentence)
{
    const std::string name = enemyName(view, place, catalog);
    const std::string bare = hasThe(name) ? name.substr(THE.size()) : name;
    return (startsSentence ? "The " : "the ") + bare;
}

std::string intentionWords(const rules::FightView& view, int place,
                           const rules::Catalog& catalog)
{
    const rules::EnemyView& enemy =
        view.enemies[static_cast<std::size_t>(place)];
    const rules::Intention& intention = enemy.intention;
    const std::string name = theEnemy(view, place, catalog);
    if (!intention.acts)
    {
        return capitalized(name) + " won't act in the enemies' turn.";
    }
    if (!intention.kind.has_value())
    {
        return "The Dark hides what " + name +
               " will do, and in the Dark every hit an enemy lands deals " +
               std::to_string(rules::DARK_EXTRA_DAMAGE) +
               " more. At Light 1 you'd see the kind of move.";
    }
    const std::string move = moveName(catalog, enemy.id, intention.move);
    if (move.empty())
    {
        const char* doing = "use a trick";
        if (*intention.kind == rules::MoveKind::Attack)
        {
            doing = "attack you";
        }
        else if (*intention.kind == rules::MoveKind::Guard)
        {
            doing = "guard itself";
        }
        return capitalized(name) + " will " + doing +
               ". The lamp is too dim to show more: at Light " +
               std::to_string(rules::BRIGHT_LIGHT) +
               " you'd see the move and its number.";
    }
    std::string text = capitalized(name) + "'s " + move + moveWords(intention);
    const std::vector<std::string> parts =
        intentionParts(enemy, view, catalog);
    if (parts.size() > 1)
    {
        std::string made;
        for (const std::string& part : parts)
        {
            made += (made.empty() ? "" : " ") + part;
        }
        text += " It's made of " + made + ".";
    }
    return text;
}

std::string statusWords(rules::Status status, int points, bool hero)
{
    const std::string n = std::to_string(points);
    const std::string head = statusWord(status) + " " + n + ": ";
    const std::string makes = hero ? "you make" : "it makes";
    const std::string turn = hero ? "your turn" : "its turn";
    switch (status)
    {
    case rules::Status::Might:
        return head + "each hit " + makes + " deals " + n +
               " more damage, for the whole fight.";
    case rules::Status::Footing:
        return head + "each Guard " + (hero ? "you gain" : "it gains") +
               " is " + n + " more, for the whole fight.";
    case rules::Status::Bleed:
        return head + "at the end of " + turn + ", " +
               (hero ? "you lose " : "it loses ") + n +
               " health, past Guard, and then the Bleed halves, rounding "
               "down.";
    case rules::Status::Shaken:
        return head + "each hit " + makes + " deals " +
               std::to_string(rules::SHAKEN_LESS) +
               " less damage. It drops by 1 at the end of " + turn + ".";
    case rules::Status::Exposed:
        return head + "each hit on " + (hero ? "you" : "it") + " deals " +
               std::to_string(rules::EXPOSED_MORE) +
               " more damage. It drops by 1 at the end of " + turn + ".";
    }
    return head;
}

std::string findWords(const rules::Find& find, const rules::Catalog& catalog)
{
    const rules::FindDef* def = catalog.findFind(find.id);
    if (def == nullptr)
    {
        return find.id;
    }
    return def->name + ": " + def->text +
           (find.broken ? ". It has broken." : ".");
}

std::string gearWords(const rules::Card& card, const rules::Catalog& catalog)
{
    const rules::CardDef* def = catalog.findCard(card.id);
    return def != nullptr ? def->name + ", in play: " + def->text + "."
                          : card.id;
}

std::string lightWords(const rules::FightView& view)
{
    std::string text = "Light " + std::to_string(view.light) + ". ";
    switch (view.visibility)
    {
    case rules::Visibility::Bright:
        text += "In the Bright, you see each enemy's move in full.";
        break;
    case rules::Visibility::Dim:
        text += "In the Dim, you see only the kind of each enemy's move.";
        break;
    case rules::Visibility::Dark:
        text += "In the Dark, you see nothing of the enemies' moves, and "
                "every hit they land deals " +
                std::to_string(rules::DARK_EXTRA_DAMAGE) + " more.";
        break;
    }
    // From Chapter 27's first balance round, the cold, which the lamp's
    // tip tells of before it sets in, and once it has, what it takes next
    const int next = rules::coldLoss(view.turn + 1);
    const std::string cold =
        next <= 1 ? " From turn " + std::to_string(rules::COLD_TURN) +
                        ", the cold sets in: as each of your turns starts, "
                        "you lose 1 health, past Guard, and 1 more each turn "
                        "after."
                  : " The cold has set in: as your next turn starts, you "
                    "lose " +
                        std::to_string(next) +
                        " health, past Guard, and 1 more each turn after.";
    return text + " The lamp burns down by 1 as each of your turns after "
                  "the first starts." +
           cold;
}

std::string guardWords(const rules::FightView& view)
{
    return "Guard " + std::to_string(view.guard) +
           ": it takes damage before your health does, and what's left of "
           "it is lost as your next turn starts.";
}

std::string staminaWords(const rules::FightView& view)
{
    return "Stamina " + std::to_string(view.stamina) +
           ": playing a card costs it. You have " +
           std::to_string(rules::STAMINA_PER_TURN) +
           " as each turn starts, and lose what's left as it ends.";
}

std::string healthWords(const rules::FightView& view)
{
    return std::to_string(view.health) + " of your " +
           std::to_string(view.maxHealth) +
           " health. At 0, the fight is lost.";
}

std::string cardName(const std::string& id, const rules::Catalog& catalog)
{
    const rules::CardDef* def = catalog.findCard(id);
    return def != nullptr && !def->name.empty() ? def->name : id;
}

std::string findName(const std::string& id, const rules::Catalog& catalog)
{
    const rules::FindDef* def = catalog.findFind(id);
    return def != nullptr && !def->name.empty() ? def->name : id;
}

std::string cardWords(const std::string& id, const rules::Catalog& catalog)
{
    const rules::CardDef* def = catalog.findCard(id);
    if (def == nullptr)
    {
        return id;
    }
    std::string kind = "Gear";
    if (def->kind == rules::CardKind::Attack)
    {
        kind = "Attack";
    }
    else if (def->kind == rules::CardKind::Skill)
    {
        kind = "Skill";
    }
    kind += def->kept ? ", Kept" : "";
    kind += def->usedUp ? ", Used up" : "";
    return def->name + ": " + std::to_string(def->cost) + " Stamina, " +
           kind + ". " + def->text + ".";
}

std::string zoneName(int level)
{
    if (level > rules::LEVELS)
    {
        return "the bottom of the cave";
    }
    switch (rules::zoneOf(level))
    {
    case rules::Zone::Upper:
        return "the upper caves";
    case rules::Zone::Flooded:
        return "the flooded middle";
    case rules::Zone::Deep:
        return "the deep";
    }
    return "";
}

std::string placeLabel(const rules::PlaceView& place)
{
    if (!place.kind.has_value())
    {
        return "?";
    }
    switch (*place.kind)
    {
    case rules::PlaceKind::Fight:
        return "Fight";
    case rules::PlaceKind::HardFight:
        return "Hard fight";
    case rules::PlaceKind::Discovery:
        return "Discovery";
    case rules::PlaceKind::Trader:
        return "Trader";
    case rules::PlaceKind::Camp:
        return "Camp";
    case rules::PlaceKind::Cache:
        return "Cache";
    case rules::PlaceKind::Boss:
        return "The bottom";
    }
    return "?";
}

}
