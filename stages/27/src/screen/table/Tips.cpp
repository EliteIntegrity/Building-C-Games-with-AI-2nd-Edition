// What each tip on the card table says, and how it's drawn, as Tips.h
// says.
#include "Tips.h"
#include <algorithm>   // std::max and std::min, to keep a tip on screen
#include <cstddef>     // std::size_t, for places
#include <vector>      // std::vector, for a tip's lines and parts
#include "screen/Palette.h"
#include "rules/Effect.h"
#include "rules/Fight.h"
#include "screen/EnemyName.h"
#include "screen/PartText.h"

namespace screen::table
{

namespace
{

// How wide a tip's words can be, the space around them, and how far a tip
// stays from what it explains
constexpr int TIP_WIDTH = 340;
constexpr int TIP_PADDING = 10;
constexpr int TIP_GAP = 8;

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
    if (times == 2)
    {
        return "twice";
    }
    return std::to_string(times) + " times";
}

// The name of a move of the enemy with this id, from the catalog, or ""
std::string moveName(const rules::Catalog& catalog, const std::string& enemy,
                     const std::string& move)
{
    const rules::EnemyDef* def = catalog.findEnemy(enemy);
    const rules::MoveDef* found =
        def != nullptr ? def->findMove(move) : nullptr;
    return found != nullptr ? found->name : "";
}

// What an enemy's intention says, as far as the lamp shows it
std::string intentionTip(const rules::FightView& view, std::size_t place,
                         const rules::Catalog& catalog)
{
    const rules::EnemyView& enemy = view.enemies[place];
    const rules::Intention& intention = enemy.intention;
    const std::string name =
        theEnemy(view, static_cast<int>(place), catalog);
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
    std::string text = capitalized(name) + "'s " + move;
    switch (*intention.kind)
    {
    case rules::MoveKind::Attack:
        text += " will hit you for " + std::to_string(*intention.amount);
        if (intention.hits.has_value() && *intention.hits > 1)
        {
            text += ", " + timesWord(*intention.hits);
        }
        text += ". Your Guard takes it first.";
        break;
    case rules::MoveKind::Guard:
        text += " will give it " + std::to_string(*intention.amount) +
                " Guard, which takes damage before its health does.";
        break;
    case rules::MoveKind::Trick:
        text += " is a trick: it neither attacks nor guards.";
        break;
    }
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

// What a status does to its holder, "you" or the enemy, as in "Might 2:
// each hit you make deals 2 more damage, for the whole fight."
std::string statusTip(rules::Status status, int points, bool hero)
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

// What the lamp's Light lets you see, and how it burns down
std::string lightTip(const rules::FightView& view)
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

}

std::string tipText(const Tip& tip, const rules::FightView& view,
                    const rules::Catalog& catalog)
{
    const auto place = static_cast<std::size_t>(tip.place);
    switch (tip.kind)
    {
    case Tip::Kind::Intention:
        return place < view.enemies.size()
                   ? intentionTip(view, place, catalog)
                   : "";
    case Tip::Kind::Status:
        if (tip.place == rules::HERO)
        {
            return statusTip(tip.status, view.statuses[tip.status], true);
        }
        return place < view.enemies.size()
                   ? statusTip(tip.status,
                               view.enemies[place].statuses[tip.status],
                               false)
                   : "";
    case Tip::Kind::Find:
    {
        const rules::FindDef* def =
            place < view.finds.size() ? catalog.findFind(view.finds[place].id)
                                      : nullptr;
        if (def == nullptr)
        {
            return "";
        }
        return def->name + ": " + def->text +
               (view.finds[place].broken ? ". It has broken." : ".");
    }
    case Tip::Kind::Gear:
    {
        const rules::CardDef* def =
            place < view.inPlay.size()
                ? catalog.findCard(view.inPlay[place].id)
                : nullptr;
        return def != nullptr ? def->name + ", in play: " + def->text + "."
                              : "";
    }
    case Tip::Kind::Light:
        return lightTip(view);
    case Tip::Kind::Guard:
        return "Guard " + std::to_string(view.guard) +
               ": it takes damage before your health does, and what's left "
               "of it is lost as your next turn starts.";
    case Tip::Kind::Stamina:
        return "Stamina " + std::to_string(view.stamina) +
               ": playing a card costs it. You have " +
               std::to_string(rules::STAMINA_PER_TURN) +
               " as each turn starts, and lose what's left as it ends.";
    case Tip::Kind::Health:
        return std::to_string(view.health) + " of your " +
               std::to_string(view.maxHealth) +
               " health. At 0, the fight is lost.";
    case Tip::Kind::None:
        break;
    }
    return "";
}

void drawTip(draw::Canvas& canvas, const std::string& text,
             const draw::Box& near)
{
    if (text.empty())
    {
        return;
    }
    const std::vector<std::string> lines = canvas.wrapText(
        text, TIP_WIDTH, draw::TextSize::Small, draw::Weight::Light);
    const int row = canvas.lineHeight(draw::TextSize::Small);
    const int width = TIP_WIDTH + 2 * TIP_PADDING;
    const int height = static_cast<int>(lines.size()) * row +
                       2 * TIP_PADDING;

    // Above what it explains if there's room, or else below it, and never
    // off the screen's edges
    int y = near.y - TIP_GAP - height;
    if (y < 0)
    {
        y = near.y + near.height + TIP_GAP;
    }
    y = std::max(0, std::min(y, draw::SCREEN_HEIGHT - height));
    int x = near.x + near.width / 2 - width / 2;
    x = std::max(4, std::min(x, draw::SCREEN_WIDTH - width - 4));

    const draw::Box box = {x, y, width, height};
    canvas.fillBox(box, {16, 14, 18, 245});
    canvas.outlineBox(box, BRASS, 2);
    int lineTop = y + TIP_PADDING;
    for (const std::string& line : lines)
    {
        canvas.drawText(line,
                        {x + TIP_PADDING, lineTop, TIP_WIDTH, row},
                        draw::TextSize::Small, draw::Align::Left, TEXT,
                        draw::Weight::Light);
        lineTop += row;
    }
}

}
