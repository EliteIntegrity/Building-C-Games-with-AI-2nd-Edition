// How the card table draws an enemy's next move, in its bubble, in the box
// the layout gives it, as TableBubble.h says.
#include "TableBubble.h"
#include <algorithm>   // std::max and std::min, for the tail and the dashes
#include <cmath>       // std::cos, std::hypot, std::lround and std::sin, for
                       // the bubble's edge
#include <cstdint>     // std::uint8_t, for the parts of a color
#include <string>      // std::string, for the move's words
#include "Icons.h"
#include "screen/Palette.h"
#include "screen/PartText.h"

namespace screen::table
{

namespace
{

// From playtest 7: the caption over an intention, in words, so nobody takes
// what an enemy will do for what's true of it now, and from the look
// survey's Job 3, over the move it's making as it makes it
constexpr const char* NEXT_LABEL = "Next move";
constexpr const char* NOW_LABEL = "Now";

// From playtest 4: the bubble's fill, darker than the cave, and from
// playtest 7, the chalk its caption and its edge are written in, the length
// of each dash of its edge and the gap after it, as the first build's
constexpr draw::Color PLATE = {8, 7, 10, 200};
constexpr draw::Color CHALK = {222, 214, 196, 235};
constexpr double DASH = 7.0;
constexpr double DASH_GAP = 4.0;

// From the look survey's Job 3: no color, for a part not drawn; how round
// the bubble's corners are, and how many steps each is drawn in; how far
// the tail reaches to each side of the middle where it leaves the body;
// and the room under the body's last row
constexpr draw::Color CLEAR = {0, 0, 0, 0};
constexpr int RADIUS = 9;
constexpr int CORNER_STEPS = 3;
constexpr int TAIL_HALF = 8;
constexpr int BODY_FOOT = 4;

// From the look survey's Job 3: the icon beside the words and the gap
// after it, and with no room there, the smaller one beside the caption;
// and while the move is made, how thick the bubble's whole edge is, and how
// much of its fill is the move's color, in thousandths
constexpr int ICON = 22;
constexpr int ICON_GAP = 6;
constexpr int SMALL_ICON = 14;
constexpr int SMALL_GAP = 4;
constexpr int NOW_EDGE = 2;
constexpr int NOW_MIX = 180;

// A point on the bubble's edge, in game units, whole or not
struct EdgePoint
{
    double x = 0.0;
    double y = 0.0;
};

// The word for a kind of move, as an intention shows it
const char* kindWord(rules::MoveKind kind)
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

// The color of a piece of an intention's parts: from the look survey's Job
// 3, the first, the move's own, in its kind's color, a status's in its
// color, and anything else in brass
draw::Color pieceColor(const std::string& piece, bool first,
                       draw::Color kind)
{
    if (first)
    {
        return kind;
    }
    for (const rules::Status status : rules::STATUSES)
    {
        if (piece.find(statusWord(status)) != std::string::npos)
        {
            return colorOf(status);
        }
    }
    return BRASS;
}

// From the look survey's Job 3, as the first build's playing out did:
// whether the enemy at this place is making its move now, from its
// EnemyMoved's beat until another enemy's, or the caver's turn, or the
// fight's end
bool making(const Scene& scene, std::size_t place)
{
    if (!scene.playing)
    {
        return false;
    }
    int acting = -1;
    for (const Beat& beat : scene.beats)
    {
        // The beats are in order, and only those that have come count
        if (beat.start > scene.now)
        {
            break;
        }
        switch (beat.event.kind)
        {
        case rules::EventKind::EnemyMoved:
            acting = beat.event.who;
            break;
        case rules::EventKind::TurnStarted:
        case rules::EventKind::FightWon:
        case rules::EventKind::FightLost:
            acting = -1;
            break;
        default:
            break;
        }
    }
    return acting == static_cast<int>(place);
}

// From the look survey's Job 3: the bubble's body, from the top of its box
// down to its last row and the room under it, and its tail below that
draw::Box bodyOf(const BubbleBox& box)
{
    const int rows =
        static_cast<int>(box.lines.size()) + (box.hits ? 1 : 0);
    const int last = rows > 0 ? box.partsTop + rows * PART_ROW
                              : box.words.y + box.words.height;
    const int foot =
        std::min(last + BODY_FOOT, box.plate.y + box.plate.height);
    return {box.plate.x, box.plate.y, box.plate.width, foot - box.plate.y};
}

// From the look survey's Job 3: the points round a quarter of a corner,
// about its middle, from this angle on, in steps of a quarter turn
void addCorner(std::vector<EdgePoint>& path, double x, double y,
               double from)
{
    constexpr double QUARTER = 1.5707963267948966;
    for (int step = 0; step <= CORNER_STEPS; ++step)
    {
        const double angle = from + QUARTER * step / CORNER_STEPS;
        path.push_back({x + RADIUS * std::cos(angle),
                        y + RADIUS * std::sin(angle)});
    }
}

// From the look survey's Job 3: the path round the bubble, along the
// middle of its outermost units, clockwise from its top left, round its
// corners and down and up its tail, under the middle of its body
std::vector<EdgePoint> edgeOf(const draw::Box& body, int tip)
{
    constexpr double HALF_TURN = 3.141592653589793;
    const double left = body.x + 0.5;
    const double top = body.y + 0.5;
    const double right = body.x + body.width - 0.5;
    const double foot = body.y + body.height - 0.5;
    const double middle = body.x + body.width / 2;
    std::vector<EdgePoint> path;
    addCorner(path, left + RADIUS, top + RADIUS, HALF_TURN);
    addCorner(path, right - RADIUS, top + RADIUS, 1.5 * HALF_TURN);
    addCorner(path, right - RADIUS, foot - RADIUS, 0.0);
    if (tip > body.y + body.height)
    {
        path.push_back({middle + TAIL_HALF, foot});
        path.push_back({middle, tip - 0.5});
        path.push_back({middle - TAIL_HALF, foot});
    }
    addCorner(path, left + RADIUS, foot - RADIUS, 0.5 * HALF_TURN);
    return path;
}

// A point on the edge as the nearest whole unit
draw::Point unitOf(EdgePoint point)
{
    return {static_cast<int>(std::lround(point.x - 0.5)),
            static_cast<int>(std::lround(point.y - 0.5))};
}

// From playtest 7, and from the look survey's Job 3 round its corners and
// its tail: draws the bubble's edge in chalk dashes, each a line, bending
// round the corners it meets, as the first build's was
void drawDashes(draw::Canvas& canvas, const std::vector<EdgePoint>& path,
                draw::Color color)
{
    bool drawing = true;
    double left = DASH;   // how much is left of the dash, or of the gap
    const std::size_t count = path.size();
    for (std::size_t place = 0; place < count; ++place)
    {
        EdgePoint from = path[place];
        const EdgePoint to = path[(place + 1) % count];
        double length = std::hypot(to.x - from.x, to.y - from.y);
        while (length > 0.01)
        {
            const double step = std::min(left, length);
            const double along = step / length;
            const EdgePoint at = {from.x + (to.x - from.x) * along,
                                  from.y + (to.y - from.y) * along};
            if (drawing && !(unitOf(from) == unitOf(at)))
            {
                canvas.drawLine(unitOf(from), unitOf(at), color, 1);
            }
            from = at;
            length -= step;
            left -= step;
            if (left <= 0.01)
            {
                drawing = !drawing;
                left = drawing ? DASH : DASH_GAP;
            }
        }
    }
}

// From the look survey's Job 3: the fill of the bubble of a move being
// made: its fill, whole, with this much of the move's color in it
draw::Color nowFill(draw::Color color)
{
    const auto mix = [](int from, int to)
    {
        return static_cast<std::uint8_t>(from + (to - from) * NOW_MIX / 1000);
    };
    return {mix(PLATE.r, color.r), mix(PLATE.g, color.g),
            mix(PLATE.b, color.b), 255};
}

// From the look survey's Job 3: draws the bubble, rounded, filled darker
// than the cave, with its tail down from the middle of its body to the
// foot of its box, toward the creature's name, and its edge: chalk dashes
// round it all, as the first build's plan was, or while the move is made,
// whole in the move's color, this color
void drawBubble(draw::Canvas& canvas, const BubbleBox& box, bool now,
                draw::Color color, int strength)
{
    const draw::Box body = bodyOf(box);
    const int foot = body.y + body.height;
    const int tip = box.plate.y + box.plate.height;
    const int middle = body.x + body.width / 2;
    const draw::Color fill = faded(now ? nowFill(color) : PLATE, strength);
    canvas.drawRoundedBox(body, RADIUS, fill,
                          now ? faded(color, strength) : CLEAR,
                          now ? NOW_EDGE : 0);

    // The tail, a row at a time, narrowing to its tip
    const int depth = tip - foot;
    for (int step = 0; step < depth; ++step)
    {
        const int half = std::max(1, TAIL_HALF * (depth - step) / depth);
        canvas.fillBox({middle - half, foot + step, 2 * half, 1}, fill);
    }
    if (!now)
    {
        drawDashes(canvas, edgeOf(body, tip),
                   faded(CHALK, strength * 3 / 4));
        return;
    }
    if (depth > 0)
    {
        // Its whole edge opens where the tail leaves the body, and runs
        // down the tail's sides to its tip
        canvas.fillBox({middle - TAIL_HALF + NOW_EDGE, foot - NOW_EDGE,
                        2 * (TAIL_HALF - NOW_EDGE), NOW_EDGE},
                       fill);
        for (const int side : {-TAIL_HALF, TAIL_HALF})
        {
            drawStroke(canvas, {middle + side, foot - 1},
                       {middle, tip - NOW_EDGE / 2}, NOW_EDGE,
                       faded(color, strength));
        }
    }
}

// From the look survey's Job 3: draws a line of text, as wide as it is,
// with its left edge here, on this row, and returns its box
draw::Box drawWords(draw::Canvas& canvas, const std::string& text, int x,
                    const draw::Box& row, draw::TextSize size,
                    draw::Color color, draw::Weight weight)
{
    const draw::Box box = {x, row.y, canvas.lineWidth(text, size, weight),
                           row.height};
    canvas.drawText(text, box, size, draw::Align::Left, color, weight);
    return box;
}

// From the look survey's Job 3: draws the caption, and the words with the
// icon beside them, each in the middle of its row: the icon on the words'
// row where there's room for it there, as there is in a row of up to four,
// or else beside the caption, so it never covers a word
void drawCaptionAndWords(draw::Canvas& canvas, const BubbleBox& box,
                         const std::string& caption, draw::Color chalk,
                         const std::string& words, draw::Color color,
                         draw::Weight weight, MoveIcon icon)
{
    const draw::TextSize tiny = draw::TextSize::Tiny;
    const draw::TextSize medium = draw::TextSize::Medium;
    const int said = canvas.lineWidth(words, medium, weight);
    const int titled =
        canvas.lineWidth(caption, tiny, draw::Weight::SemiBold);
    const auto start = [&box](int wide)
    { return box.left + (box.width - wide) / 2; };
    if (ICON + ICON_GAP + said <= box.width)
    {
        drawWords(canvas, caption, start(titled), box.caption, tiny, chalk,
                  draw::Weight::SemiBold);
        const int x = start(ICON + ICON_GAP + said);
        drawMoveIcon(canvas, icon,
                     {x, box.words.y + (box.words.height - ICON) / 2, ICON,
                      ICON},
                     color);
        drawWords(canvas, words, x + ICON + ICON_GAP, box.words, medium,
                  color, weight);
        return;
    }
    const int x = start(SMALL_ICON + SMALL_GAP + titled);
    drawMoveIcon(canvas, icon,
                 {x, box.caption.y + (box.caption.height - SMALL_ICON) / 2,
                  SMALL_ICON, SMALL_ICON},
                 color);
    drawWords(canvas, caption, x + SMALL_ICON + SMALL_GAP, box.caption,
              tiny, chalk, draw::Weight::SemiBold);
    drawWords(canvas, words, start(said), box.words, medium, color, weight);
}

}

NextMove nextMoveOf(const Scene& scene, std::size_t place)
{
    const ShownEnemy& enemy = scene.shown.enemies[place];
    const rules::Intention& intention = enemy.intention;
    const bool spent = enemy.moved && !making(scene, place);
    if (scene.shown.over || !alive(enemy) || spent || !intention.acts ||
        !intention.kind.has_value())
    {
        return {};
    }
    const rules::EnemyView seen = {enemy.id, enemy.health, enemy.maxHealth,
                                   enemy.guard, intention, enemy.statuses};
    return {intentionParts(seen, scene.view, scene.catalog),
            intention.hits.value_or(1)};
}

void drawNextMove(draw::Canvas& canvas, const Scene& scene,
                  std::size_t place, const BubbleBox& box, int strength)
{
    const ShownEnemy& enemy = scene.shown.enemies[place];
    const rules::Intention& intention = enemy.intention;
    const bool now = making(scene, place);

    // What's done is done, and isn't next
    if (enemy.moved && !now)
    {
        const std::string done = "Done";
        const int wide = canvas.lineWidth(done, draw::TextSize::Medium,
                                          draw::Weight::Light);
        drawWords(canvas, done, box.left + (box.width - wide) / 2,
                  box.words, draw::TextSize::Medium,
                  faded(HIDDEN, strength), draw::Weight::Light);
        return;
    }

    // Its words and icon: its kind and number, in its kind's color, or
    // what the Dark hides, or that it won't act
    const bool known = intention.acts && intention.kind.has_value();
    std::string words = !intention.acts ? "Won't act" : "Hidden";
    draw::Color color = HIDDEN;
    MoveIcon icon = !intention.acts ? MoveIcon::WontAct : MoveIcon::Hidden;
    if (known)
    {
        words = kindWord(*intention.kind);
        if (intention.amount.has_value())
        {
            words += " " + std::to_string(*intention.amount);
        }
        color = colorOf(*intention.kind);
        icon = moveIcon(*intention.kind);
    }
    drawBubble(canvas, box, now, color, strength);
    drawCaptionAndWords(
        canvas, box, now ? NOW_LABEL : NEXT_LABEL,
        faded(now ? color : CHALK, strength), words,
        faded(color, strength),
        known ? draw::Weight::SemiBold : draw::Weight::Light, icon);
    if (!known)
    {
        return;
    }

    // The move's name and parts, in Tiny lines of spans, each piece in its
    // color, and how many times it hits, each line in the middle
    const std::vector<std::string> pieces = nextMoveOf(scene, place).pieces;
    int y = box.partsTop;
    for (const PartLine& line : box.lines)
    {
        std::vector<draw::Span> spans;
        for (const PartPiece& piece : line)
        {
            if (piece.piece < pieces.size())
            {
                spans.push_back({piece.text,
                                 faded(pieceColor(pieces[piece.piece],
                                                  piece.piece == 0, color),
                                       strength)});
            }
        }
        canvas.drawSpans(spans, {box.left, y, box.width, PART_ROW},
                         draw::TextSize::Tiny, draw::Align::Center);
        y += PART_ROW;
    }
    if (box.hits)
    {
        const int hits = intention.hits.value_or(1);
        canvas.drawText(hits == 2 ? "hits twice"
                                  : "hits " + std::to_string(hits) +
                                        " times",
                        {box.left, y, box.width, PART_ROW},
                        draw::TextSize::Tiny, draw::Align::Center,
                        faded(DAMAGE, strength), draw::Weight::SemiBold);
    }
}

}
