// The card table's help, from the look survey's Job 6: the first turn's
// help lines, the line beside the target a card is aimed at, and a lost
// fight's end's box, and from playtest 11 a won fight's, as TableDraw.h
// says.
#include <algorithm>   // std::clamp, std::max and std::min, for lines
#include <string>      // std::string, for what the lines say
#include <vector>      // std::vector, for an aimed card's lines
#include "screen/Palette.h"
#include "TableDraw.h"
#include "words/Words.h"

namespace screen::table
{

namespace
{

// What the first turn's two help lines say, in the screens' own words,
// since the runner's show never says them
constexpr const char* PLAY_HELP =
    "Click a card to pick it up, or drag it to play it.";
constexpr const char* NEXT_HELP =
    "Over each enemy is the move it makes when you end your turn.";

// The size the lines are in, the book's own; how far a line's plate
// reaches past its words, and how round its corners are, each line's plate
// right under the one before it; and how far clear of an enemy's next move
// and name a help line stays
constexpr draw::TextSize SIZE = draw::TextSize::Small;
constexpr int PLATE_SIDE = 10;
constexpr int PLATE_ROUND = 6;
constexpr int CLEARANCE = 4;

// The highest a line goes, under the bar, and the middle of the help lines,
// from the look survey's seams Undo's reason's, so they line up
constexpr int UNDER_BAR = UNDO_REASON.y;
constexpr int HELP_MIDDLE = UNDO_REASON.x + UNDO_REASON.width / 2;

// How wide an aimed card's line is before it wraps, how far over the
// target's next move it is, and how near the screen's sides it comes
constexpr int AIM_WIDTH = 560;
constexpr int AIM_GAP = 6;
constexpr int SIDE_MARGIN = 8;

// A fight's end's box, from playtest 11 a won fight's as a lost one's: how
// dark its veil over the table is, its frame's fill, how round its corners
// are, and how far in its inner line is
constexpr draw::Color END_VEIL = {0, 0, 0, 150};
constexpr draw::Color END_FILL = {32, 26, 22};
constexpr int END_ROUND = 10;
constexpr int END_INSET = 7;

// The color of nothing, for a rounded box's edge left out
constexpr draw::Color NONE = {0, 0, 0, 0};

// The plate a line of these words goes on, with its middle across at this
// point and its top at this height
draw::Box plateOf(const draw::Canvas& canvas, const std::string& words,
                  int middle, int top)
{
    const int wide =
        canvas.lineWidth(words, SIZE, draw::Weight::Light) + 2 * PLATE_SIDE;
    return {middle - wide / 2, top, wide, canvas.lineHeight(SIZE)};
}

// Draws a line of words in the middle of its plate, on it, in this color
void drawPlated(draw::Canvas& canvas, const std::string& words,
                const draw::Box& plate, draw::Color color)
{
    canvas.drawRoundedBox(plate, PLATE_ROUND, PANEL, NONE, 0);
    canvas.drawText(words, plate, SIZE, draw::Align::Center, color,
                    draw::Weight::Light);
}

// Whether a box shares any unit with another
bool overlaps(const draw::Box& a, const draw::Box& b)
{
    return a.x < b.x + b.width && b.x < a.x + a.width &&
           a.y < b.y + b.height && b.y < a.y + a.height;
}

// Whether a box covers any enemy's next move or name, as each is laid out
// now, or comes nearer to one than CLEARANCE
bool coversEnemy(const Scene& scene, const draw::Box& box)
{
    const draw::Box near = {box.x - CLEARANCE, box.y - CLEARANCE,
                            box.width + 2 * CLEARANCE,
                            box.height + 2 * CLEARANCE};
    for (const std::size_t place : onTable(scene.shown, scene.now))
    {
        const EnemyParts parts = enemyPartsNow(scene, place);
        if (overlaps(near, parts.plate) || overlaps(near, parts.name))
        {
            return true;
        }
    }
    return false;
}

// Draws the first turn's help lines, under Undo's reason where it shows,
// each only where it covers no enemy's next move or name
void drawFirstTurn(draw::Canvas& canvas, const Scene& scene)
{
    int top = UNDER_BAR;
    if (reasonShown(scene))
    {
        top += UNDO_REASON.height;
    }
    for (const char* words : {PLAY_HELP, NEXT_HELP})
    {
        const draw::Box plate = plateOf(canvas, words, HELP_MIDDLE, top);
        if (coversEnemy(scene, plate))
        {
            return;
        }
        drawPlated(canvas, words, plate, TEXT);
        top += plate.height;
    }
}

// Draws the line saying what the card picked up will do to the enemy it's
// aimed at, over the target's next move, in its column, or where there's no
// room there, over its figure, in the lamp's color, as the target is lit
void drawAimed(draw::Canvas& canvas, const Scene& scene)
{
    const auto card = static_cast<std::size_t>(scene.picked);
    const rules::CardDef* def =
        scene.catalog.findCard(scene.shown.hand[card].id);
    if (def == nullptr)
    {
        return;
    }
    const std::string said =
        def->name + " at " +
        words::theEnemy(scene.view, scene.aimed, scene.catalog) + ": " +
        def->text;
    const std::vector<std::string> lines =
        canvas.wrapText(said, AIM_WIDTH, SIZE, draw::Weight::Light);
    const int row = canvas.lineHeight(SIZE);
    const int tall = static_cast<int>(lines.size()) * row;
    const EnemyParts parts =
        enemyPartsNow(scene, static_cast<std::size_t>(scene.aimed));
    int top = parts.plate.y - AIM_GAP - tall;
    if (top < UNDER_BAR)
    {
        top = parts.figure.y + (parts.figure.height - tall) / 2;
    }
    const int middle = middleOf(parts.box).x;
    for (const std::string& line : lines)
    {
        draw::Box plate = plateOf(canvas, line, middle, top);
        plate.x = std::clamp(plate.x, SIDE_MARGIN,
                             draw::SCREEN_WIDTH - SIDE_MARGIN - plate.width);
        drawPlated(canvas, line, plate, LIGHT);
        top += row;
    }
}

// How far a fight's end has come in, in thousandths: as its FightLost or,
// from playtest 11, its FightWon beat runs, and wholly once it's done
int endStrength(const Scene& scene)
{
    int strength = 1000;
    for (const Beat& beat : scene.beats)
    {
        const int p = progressOf(beat, scene.now);
        if (p >= 0 && (beat.event.kind == rules::EventKind::FightLost ||
                       beat.event.kind == rules::EventKind::FightWon))
        {
            strength = p;
        }
    }
    return strength;
}

}

void drawHelp(draw::Canvas& canvas, const Scene& scene)
{
    if (scene.shown.over)
    {
        return;
    }
    if (scene.picked >= 0)
    {
        if (scene.aimed >= 0 && static_cast<std::size_t>(scene.picked) <
                                    scene.shown.hand.size())
        {
            drawAimed(canvas, scene);
        }
        return;
    }
    if (scene.shown.turn == 1 && !scene.dragging)
    {
        drawFirstTurn(canvas, scene);
    }
}

draw::Box drawEnd(draw::Canvas& canvas, const Scene& scene)
{
    if (!endShown(scene))
    {
        return draw::Box{};
    }

    // The table dims as the end's beat comes in; the box is there at once,
    // so its button is always where a click finds it. From playtest 11, a
    // won fight's is a lost one's, but for its heading, each box as big as
    // its heading and button need
    canvas.fillBox(draw::SCREEN, faded(END_VEIL, endStrength(scene)));
    const bool won = scene.shown.won;
    const std::string heading = won ? "You won" : "You lost";
    const draw::Weight weight = draw::Weight::SemiBold;
    const EndBox box = endBox(canvas.lineWidth(heading, END_HEADING, weight),
                              canvas.lineHeight(END_HEADING));
    const draw::Box& frame = box.frame;
    canvas.drawRoundedBox(frame, END_ROUND, END_FILL, BRASS, 2);
    canvas.drawRoundedBox({frame.x + END_INSET, frame.y + END_INSET,
                           frame.width - 2 * END_INSET,
                           frame.height - 2 * END_INSET},
                          END_ROUND - 4, NONE, BRASS_DULL, 1);
    canvas.drawText(heading, box.heading, END_HEADING, draw::Align::Center,
                    won ? HEALING : DAMAGE, weight);
    drawTableButton(canvas, scene, END_BUTTON, scene.leave, true);
    return frame;
}

}
