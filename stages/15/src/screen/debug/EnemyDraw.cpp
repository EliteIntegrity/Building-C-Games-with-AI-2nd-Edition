#include "EnemyDraw.h"
#include <string>    // std::string, for the lines of an enemy's box
#include "DebugDraw.h"
#include "rules/Enemy.h"
#include "screen/EnemyName.h"
#include "screen/PartText.h"

namespace screen::debug
{

namespace
{

// The space between a box's side and its text, in a box of the usual width
// and in a narrow one, and between its top and its first line
constexpr int PADDING = 10;
constexpr int NARROW_PADDING = 6;
constexpr int TOP_INSET = 8;

// The step from one line of an enemy's box to the next, in Small text and in
// Tiny, and the space under the Tiny lines of an intention's parts
constexpr int ENEMY_ROW = 26;
constexpr int TINY_ROW = 18;
constexpr int PARTS_GAP = 2;

// The tab on the top edge of a box of an enemy that has just arrived: what
// it says, the space around its text, how far in from the box's right-hand
// corner it is, and how far down into the box it reaches
constexpr const char* ARRIVED_LABEL = "Arrived";
constexpr int TAB_PADDING = 4;
constexpr int TAB_INSET = 8;
constexpr int TAB_OVERLAP = 6;

// Where an enemy's lines go in its box, and what size their text is
struct Layout
{
    int x = 0;           // the left edge of the text
    int width = 0;       // how wide a line can be
    int row = 0;         // the step from one line to the next
    draw::TextSize size = draw::TextSize::Small;
    bool narrow = false;
};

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

// Pieces of text, joined with spaces into lines of spans no wider than this
// in Tiny text, never breaking a piece between lines: the first piece in
// the text's color, and each after it in brass, with the space before it
std::vector<std::vector<draw::Span>> packPieces(
    const draw::Canvas& canvas, const std::vector<std::string>& pieces,
    int width)
{
    std::vector<std::vector<draw::Span>> lines;
    std::string line;
    for (std::size_t place = 0; place < pieces.size(); ++place)
    {
        const draw::Color color = place == 0 ? TEXT : EDGE;
        const std::string longer = line + " " + pieces[place];
        if (line.empty() ||
            canvas.lineWidth(longer, draw::TextSize::Tiny,
                             draw::Weight::Light) > width)
        {
            lines.push_back({draw::Span{pieces[place], color}});
            line = pieces[place];
        }
        else
        {
            lines.back().push_back(draw::Span{" " + pieces[place], color});
            line = longer;
        }
    }
    return lines;
}

// Draws a line of an enemy's box from this height, in its layout's size,
// unless it says nothing
void drawRow(draw::Canvas& canvas, const Layout& layout, int y,
             const std::string& text, draw::Color color,
             draw::Weight weight = draw::Weight::Light)
{
    if (!text.empty())
    {
        canvas.drawText(text, {layout.x, y, layout.width, layout.row},
                        layout.size, draw::Align::Left, color, weight);
    }
}

// Draws an enemy's statuses from this height: on one line in the usual
// size when they fit and the box isn't narrow, or else in Tiny lines
void drawStatuses(draw::Canvas& canvas, const Layout& layout, int y,
                  const rules::StatusPoints& points, draw::Color color)
{
    const std::vector<std::string> items = statusItems(points);
    std::vector<std::string> lines =
        packItems(canvas, items, layout.width, draw::TextSize::Small);
    draw::TextSize size = draw::TextSize::Small;
    int row = ENEMY_ROW;
    if (layout.narrow || lines.size() > 1)
    {
        lines = packItems(canvas, items, layout.width, draw::TextSize::Tiny);
        size = draw::TextSize::Tiny;
        row = TINY_ROW;
    }
    for (const std::string& line : lines)
    {
        canvas.drawText(line, {layout.x, y, layout.width, row}, size,
                        draw::Align::Left, color, draw::Weight::Light);
        y += row;
    }
}

// Draws the tab on the top edge of an enemy's box, near its right-hand
// corner, that says the enemy has just arrived, its text Tiny on a narrow
// box
void drawArrivedTab(draw::Canvas& canvas, const draw::Box& area, bool narrow)
{
    const draw::TextSize size =
        narrow ? draw::TextSize::Tiny : draw::TextSize::Small;
    const int width = canvas.lineWidth(ARRIVED_LABEL, size,
                                       draw::Weight::SemiBold) +
                      2 * TAB_PADDING;
    const int height = canvas.lineHeight(size) + 2 * TAB_PADDING;
    const draw::Box tab = {area.x + area.width - TAB_INSET - width,
                           area.y + TAB_OVERLAP - height, width, height};
    drawBox(canvas, tab, FACE_LIFTED, EDGE, 1);
    canvas.drawText(ARRIVED_LABEL, tab, size, draw::Align::Center, TEXT,
                    draw::Weight::SemiBold);
}

// Draws what a living enemy will do, or that it won't act, from this
// height, in brass, with what the Dark hides dim: the intention, the move's
// name and the parts of its number in Tiny lines under it, and how many
// times an attack lands when it's more than once. Returns where the next
// line goes
int drawIntention(draw::Canvas& canvas, const Layout& layout, int y,
                  const rules::FightView& view, std::size_t place,
                  const rules::Catalog& catalog)
{
    const rules::EnemyView& enemy = view.enemies[place];
    const rules::Intention& intention = enemy.intention;
    const bool hidden = intention.acts && !intention.kind.has_value();
    drawRow(canvas, layout, y, intentionText(enemy), hidden ? DIM : EDGE);
    int next = y + layout.row;
    if (enemy.health <= 0)
    {
        return next;
    }

    // The name and the parts come just under the number, packed to the
    // box's width
    const std::vector<std::vector<draw::Span>> parts = packPieces(
        canvas, intentionParts(enemy, view, catalog), layout.width);
    for (const std::vector<draw::Span>& line : parts)
    {
        canvas.drawSpans(line, {layout.x, next, layout.width, TINY_ROW},
                         draw::TextSize::Tiny, draw::Align::Left);
        next += TINY_ROW;
    }
    if (!parts.empty())
    {
        next += PARTS_GAP;
    }
    const std::string hits = hitsText(intention);
    if (!hits.empty())
    {
        drawRow(canvas, layout, next, hits, EDGE);
        next += layout.row;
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

void drawEnemy(draw::Canvas& canvas, const draw::Box& area,
               const rules::FightView& view, std::size_t place,
               const rules::Catalog& catalog, bool target, bool arrived)
{
    drawBox(canvas, area, PANEL, target ? EDGE : DIM, target ? 3 : 1);

    // A narrow box, in a crowded row, has Tiny text, closer together
    Layout layout;
    layout.narrow = area.width < ENEMY_WIDTH;
    const int padding = layout.narrow ? NARROW_PADDING : PADDING;
    layout.x = area.x + padding;
    layout.width = area.width - 2 * padding;
    layout.row = layout.narrow ? TINY_ROW : ENEMY_ROW;
    layout.size = layout.narrow ? draw::TextSize::Tiny : draw::TextSize::Small;

    const rules::EnemyView& enemy = view.enemies[place];
    const draw::Color color = enemy.health > 0 ? TEXT : DIM;
    const int y = area.y + TOP_INSET;
    drawRow(canvas, layout, y,
            capitalized(enemyName(view, static_cast<int>(place), catalog)),
            color, draw::Weight::SemiBold);
    drawRow(canvas, layout, y + layout.row,
            std::to_string(enemy.health) + " / " +
                std::to_string(enemy.maxHealth) + " health",
            color);
    drawRow(canvas, layout, y + 2 * layout.row,
            "Guard " + std::to_string(enemy.guard), color);

    // What it will do comes next, unless the fight is over, which has
    // nothing more to show. The statuses come after
    int statusTop = y + 3 * layout.row;
    if (!view.over)
    {
        statusTop =
            drawIntention(canvas, layout, statusTop, view, place, catalog);
    }
    drawStatuses(canvas, layout, statusTop, enemy.statuses, color);

    if (arrived && enemy.health > 0)
    {
        drawArrivedTab(canvas, area, layout.narrow);
    }
}

}
