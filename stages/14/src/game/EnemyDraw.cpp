#include "EnemyDraw.h"
#include <string>    // std::string, for the lines of an enemy's box
#include "DebugDraw.h"
#include "PartText.h"
#include "rules/Enemy.h"
#include "rules/EnemyName.h"

namespace game
{

namespace
{

// The space inside an enemy's box, and inside a narrow enemy's box
constexpr float PADDING = 12.0f;
constexpr float NARROW_PADDING = 8.0f;

// The tab on the top edge of a box of an enemy that has just arrived: what
// it says, the space around its text, how far in from the box's right-hand
// corner it is, and how far down into the box it reaches
constexpr const char* ARRIVED_LABEL = "Arrived";
constexpr float TAB_PADDING = 4.0f;
constexpr float TAB_INSET = 8.0f;
constexpr float TAB_OVERLAP = 6.0f;

// The space from one line of an enemy's box to the next, of a narrow
// enemy's, and of tiny text, and the space above and below the tiny lines
// of an intention's parts
constexpr float ENEMY_LINE = 28.0f;
constexpr float NARROW_ENEMY_LINE = 16.0f;
constexpr float TINY_LINE = 12.0f;
constexpr float PARTS_GAP = 4.0f;

// The name of a kind of move, as an intention shows it
const char* moveKindName(rules::MoveKind kind)
{
    switch (kind)
    {
    case rules::MoveKind::Attack:
        return "Attack";
    case rules::MoveKind::Guard:
        return "Guard";
    case rules::MoveKind::Trick:
        return "Trick";
    }
    return "Move";
}

// What you can see of what a living enemy will do in the enemies' turn:
// whether it will act at all, whatever the Light, as in "Next: won't act",
// and of a move it will make, its kind and number in the Bright, such as
// "Next: Attack 6", its kind in the Dim, and in the Dark, "Next: hidden".
// Empty for an enemy that's dead
std::string intentionText(const rules::EnemyView& enemy)
{
    if (enemy.health <= 0)
    {
        return "";
    }
    const rules::Intention& intention = enemy.intention;
    if (!intention.acts)
    {
        return "Next: won't act";
    }
    if (!intention.kind.has_value())
    {
        return "Next: hidden";
    }
    std::string text = std::string("Next: ") + moveKindName(*intention.kind);
    if (intention.amount.has_value())
    {
        text += " " + std::to_string(*intention.amount);
    }
    return text;
}

// How many times an attack's hit lands, where that shows and it's more than
// once, as the line under its number says it: "hits twice" or "hits 3
// times". Empty otherwise
std::string hitsText(const rules::Intention& intention)
{
    if (!intention.hits.has_value() || *intention.hits <= 1)
    {
        return "";
    }
    if (*intention.hits == 2)
    {
        return "hits twice";
    }
    return "hits " + std::to_string(*intention.hits) + " times";
}

// Pieces of text joined with spaces into lines of at most this many
// characters, never breaking a piece between lines
std::vector<std::string> packPieces(const std::vector<std::string>& pieces,
                                    std::size_t characters)
{
    std::vector<std::string> lines;
    std::string line;
    for (const std::string& piece : pieces)
    {
        if (!line.empty() && line.size() + 1 + piece.size() > characters)
        {
            lines.push_back(line);
            line.clear();
        }
        line += (line.empty() ? "" : " ") + piece;
    }
    if (!line.empty())
    {
        lines.push_back(line);
    }
    return lines;
}

// Draws an enemy's statuses from this height, in the box's width, after
// this much space at its left: on one line in the usual size when they fit
// and the box isn't narrow, or else in tiny lines
void drawStatuses(SDL_Renderer* renderer, const SDL_FRect& area, float y,
                  float padding, bool narrow,
                  const rules::StatusPoints& points)
{
    const std::vector<std::string> items = statusItems(points);
    const float width = area.w - 2.0f * padding;
    std::vector<std::string> lines =
        packItems(items, charactersIn(width, SMALL));
    float scale = SMALL;
    if (narrow || lines.size() > 1)
    {
        lines = packItems(items, charactersIn(width, TINY));
        scale = TINY;
    }
    for (const std::string& line : lines)
    {
        drawText(renderer, area.x + padding, y, scale, line);
        y += scale == SMALL ? ENEMY_LINE : TINY_LINE;
    }
}

// Draws the tab on the top edge of an enemy's box, near its right-hand
// corner, that says the enemy has just arrived, its text tiny on a narrow
// box
void drawArrivedTab(SDL_Renderer* renderer, const SDL_FRect& area,
                    bool narrow)
{
    const float scale = narrow ? TINY : SMALL;
    const float width = textWidth(ARRIVED_LABEL, scale) + 2.0f * TAB_PADDING;
    const float height = textHeight(scale) + 2.0f * TAB_PADDING;
    const SDL_FRect tab = {area.x + area.w - TAB_INSET - width,
                           area.y + TAB_OVERLAP - height, width, height};
    drawBox(renderer, tab, FACE_LIFTED, EDGE, 1);
    setColor(renderer, TEXT);
    drawText(renderer, tab.x + TAB_PADDING, tab.y + TAB_PADDING, scale,
             ARRIVED_LABEL);
}

// Draws what a living enemy will do, or that it won't act, from this
// height, in brass, with what the Dark hides dim: the intention, the move's
// name and the parts of its number in tiny lines under it, and how many
// times an attack lands when it's more than once. Returns where the next
// line goes
float drawIntention(SDL_Renderer* renderer, const SDL_FRect& area, float y,
                    float padding, bool narrow, const rules::FightView& view,
                    std::size_t place, const rules::Catalog& catalog)
{
    const rules::EnemyView& enemy = view.enemies[place];
    const rules::Intention& intention = enemy.intention;
    const float scale = narrow ? TINY : SMALL;
    const float line = narrow ? NARROW_ENEMY_LINE : ENEMY_LINE;
    const float x = area.x + padding;
    const bool hidden = intention.acts && !intention.kind.has_value();
    setColor(renderer, hidden ? DIM : EDGE);
    drawText(renderer, x, y, scale, intentionText(enemy));
    if (enemy.health <= 0)
    {
        return y + line;
    }

    // The name and the parts come just under the number, packed to the
    // box's width
    const std::vector<std::string> parts =
        packPieces(intentionParts(enemy, view, catalog),
                   charactersIn(area.w - 2.0f * padding, TINY));
    float next = y + line;
    if (!parts.empty())
    {
        float partsY = y + textHeight(scale) + PARTS_GAP;
        for (const std::string& piece : parts)
        {
            drawText(renderer, x, partsY, TINY, piece);
            partsY += TINY_LINE;
        }
        next = partsY + PARTS_GAP;
    }
    const std::string hits = hitsText(intention);
    if (!hits.empty())
    {
        drawText(renderer, x, next, scale, hits);
        next += line;
    }
    return next;
}

}

std::vector<std::size_t> enemiesShown(const rules::FightView& view)
{
    // The dead keep their places in the View, so a fight that calls enemies
    // in can hold more than the row has room for. Then only the living,
    // no more than MOST_ENEMIES, have boxes
    const bool roomy = view.enemies.size() <= ROOMY_ENEMIES;
    std::vector<std::size_t> shown;
    for (std::size_t place = 0; place < view.enemies.size(); ++place)
    {
        if (roomy || view.enemies[place].health > 0)
        {
            shown.push_back(place);
        }
    }
    return shown;
}

std::vector<bool> newArrivals(const std::vector<rules::Event>& events,
                              std::size_t enemies)
{
    // From the latest event back to the last TurnEnded, or to the first
    std::vector<bool> arrived(enemies, false);
    for (auto event = events.rbegin(); event != events.rend(); ++event)
    {
        if (event->kind == rules::EventKind::TurnEnded)
        {
            break;
        }
        const auto place = static_cast<std::size_t>(event->who);
        if (event->kind == rules::EventKind::Arrived && event->who >= 0 &&
            place < enemies)
        {
            arrived[place] = true;
        }
    }
    return arrived;
}

void drawEnemy(SDL_Renderer* renderer, const SDL_FRect& area,
               const rules::FightView& view, std::size_t place,
               const rules::Catalog& catalog, bool target, bool arrived)
{
    drawBox(renderer, area, PANEL, target ? EDGE : DIM, target ? 3 : 1);

    // A narrow box, in a crowded row, has tiny text, closer together
    const bool narrow = area.w < ENEMY_WIDTH;
    const float scale = narrow ? TINY : SMALL;
    const float line = narrow ? NARROW_ENEMY_LINE : ENEMY_LINE;
    const float padding = narrow ? NARROW_PADDING : PADDING;

    const rules::EnemyView& enemy = view.enemies[place];
    const std::string name =
        rules::enemyName(view, static_cast<int>(place), catalog);
    const float x = area.x + padding;
    const float y = area.y + padding;
    setColor(renderer, enemy.health > 0 ? TEXT : DIM);
    drawText(renderer, x, y, scale, capitalized(name));
    drawText(renderer, x, y + line, scale,
             std::to_string(enemy.health) + " / " +
                 std::to_string(enemy.maxHealth) + " health");
    drawText(renderer, x, y + 2.0f * line, scale,
             "Guard " + std::to_string(enemy.guard));

    // What it will do comes next, unless the fight is over, which has
    // nothing more to show. The statuses come after
    float statusTop = y + 3.0f * line;
    if (!view.over)
    {
        statusTop = drawIntention(renderer, area, statusTop, padding, narrow,
                                  view, place, catalog);
    }
    setColor(renderer, enemy.health > 0 ? TEXT : DIM);
    drawStatuses(renderer, area, statusTop, padding, narrow,
                 enemy.statuses);

    if (arrived && enemy.health > 0)
    {
        drawArrivedTab(renderer, area, narrow);
    }
}

}
