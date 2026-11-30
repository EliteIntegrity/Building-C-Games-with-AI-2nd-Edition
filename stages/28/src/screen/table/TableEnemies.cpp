// How the card table draws the enemies: their panels, health, Guard,
// statuses, intentions on their plates, arrivals, and from playtest 7 the
// enemy a card is aimed at, as TableDraw.h says.
#include <string>    // std::string, for an enemy's lines
#include "Icons.h"
#include "screen/Palette.h"
#include "TableDraw.h"
#include "words/Words.h"
#include "screen/PartText.h"

namespace screen::table
{

namespace
{

// What the tab on a new arrival's box says
constexpr const char* ARRIVED_LABEL = "Arrived";

// From playtest 7: the caption on the plate an intention sits on, in
// words, so nobody takes what an enemy will do for what's true of it now
constexpr const char* NEXT_LABEL = "Next move";

// From playtest 4: the plate an intention sits on, darker than its panel,
// and from playtest 7, the chalk its caption is written in, the length of
// each dash of its edge and the gap after it, and how far its tail reaches
// toward the figure, as a speech bubble's does
constexpr draw::Color PLATE = {8, 7, 10, 200};
constexpr draw::Color CHALK = {222, 214, 196, 235};
constexpr int DASH = 7;
constexpr int DASH_GAP = 4;
constexpr int TAIL = 10;

// From playtest 7: how strong the lamp's wash over the enemy a card is
// aimed at is, in thousandths
constexpr int AIMED_WASH = 130;

// The text with a capital at its start, as a name on its own is shown
std::string capitalized(std::string text)
{
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
    {
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    }
    return text;
}

// Whether the enemies on the table now are in two rows of short boxes
bool compactNow(const Scene& scene)
{
    return compactRows(onTable(scene.shown, scene.now).size());
}

// The color of a piece of an intention's parts: the first, the move's
// own, plain, a status's in its color, and anything else in brass
draw::Color pieceColor(const std::string& piece, bool first)
{
    if (first)
    {
        return TEXT;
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

// From Part 5's review: what the plate of the enemy at this place says
// under its kind, as its box must find room for: nothing once it has
// moved, or where there's no plate or the lamp hides its move
NextMove nextMoveOf(const Scene& scene, std::size_t place)
{
    const ShownEnemy& enemy = scene.shown.enemies[place];
    const rules::Intention& intention = enemy.intention;
    if (scene.shown.over || !alive(enemy) || enemy.moved ||
        !intention.acts || !intention.kind.has_value())
    {
        return {};
    }
    const rules::EnemyView seen = {enemy.id, enemy.health, enemy.maxHealth,
                                   enemy.guard, intention, enemy.statuses};
    return {intentionParts(seen, scene.view, scene.catalog),
            intention.hits.value_or(1)};
}

// Draws an enemy's health as a bar, with its numbers on it, from playtest
// 7 as the caver's are, "X / Y health", or only "X / Y" where a short box
// has no room for the word
void drawHealth(draw::Canvas& canvas, const EnemyParts& parts,
                const ShownEnemy& enemy, int strength)
{
    const draw::Box& bar = parts.health;
    canvas.fillBox(bar, faded(HEALTH_LOST, strength));
    const int most = enemy.maxHealth > 0 ? enemy.maxHealth : 1;
    const int left = enemy.health > 0 ? enemy.health : 0;
    canvas.fillBox({bar.x, bar.y, bar.width * left / most, bar.height},
                   faded(HEALTH, strength));
    const std::string numbers =
        std::to_string(left) + " / " + std::to_string(enemy.maxHealth);
    const std::string said = numbers + " health";
    const bool fits = canvas.lineWidth(said, draw::TextSize::Tiny,
                                       draw::Weight::SemiBold) <= bar.width;
    canvas.drawText(fits ? said : numbers, bar, draw::TextSize::Tiny,
                    draw::Align::Center, faded(TEXT, strength),
                    draw::Weight::SemiBold);
}

// From playtest 7: draws an enemy's Guard now on a row of its own, under its
// health, as the caver's is, "Guard 0" dimmed when it has none, so the
// Guard on its next move's plate is never taken for it
void drawGuard(draw::Canvas& canvas, const EnemyParts& parts,
               const ShownEnemy& enemy, int strength)
{
    const draw::Box& row = parts.guard;
    const int size = row.height - 4;
    drawGuardIcon(canvas, {row.x, row.y + 2, size, size});
    canvas.drawText("Guard " + std::to_string(enemy.guard),
                    {row.x + size + 6, row.y, row.width - size - 6,
                     row.height},
                    draw::TextSize::Small, draw::Align::Left,
                    faded(enemy.guard > 0 ? GUARD : DIM, strength),
                    draw::Weight::SemiBold);
}

// From playtest 7: draws a line of dashes from one point to another, across
// or down, as the plate's chalk edge is drawn
void drawDashes(draw::Canvas& canvas, draw::Point from, draw::Point to,
                draw::Color color)
{
    const bool across = from.y == to.y;
    const int length = across ? to.x - from.x : to.y - from.y;
    for (int at = 0; at < length; at += DASH + DASH_GAP)
    {
        const int end = at + DASH < length ? at + DASH : length;
        if (across)
        {
            canvas.drawLine({from.x + at, from.y}, {from.x + end, from.y},
                            color, 1);
        }
        else
        {
            canvas.drawLine({from.x, from.y + at}, {from.x, from.y + end},
                            color, 1);
        }
    }
}

// From playtest 7: draws the plate an intention sits on, from Part 5's
// review where the layout puts it, darker than the panel, edged in chalk
// dashes, as the first build's bubble was, and captioned "Next move", with
// a tail toward the figure, as a speech bubble has: down from its foot in a
// tall box, and left from its side in a short one, whose figure is there.
// Only its words are in its kind's color
void drawNextPlate(draw::Canvas& canvas, const EnemyParts& parts,
                   int strength)
{
    const draw::Box& plate = parts.plate;
    canvas.fillBox(plate, faded(PLATE, strength));
    const draw::Color edge = faded(CHALK, strength * 3 / 4);
    const int right = plate.x + plate.width;
    const int foot = plate.y + plate.height;
    drawDashes(canvas, {plate.x, plate.y}, {right, plate.y}, edge);
    drawDashes(canvas, {plate.x, foot}, {right, foot}, edge);
    drawDashes(canvas, {plate.x, plate.y}, {plate.x, foot}, edge);
    drawDashes(canvas, {right, plate.y}, {right, foot}, edge);

    // The tail, a triangle of lines narrowing toward the figure
    for (int step = 0; step < TAIL; ++step)
    {
        const int half = TAIL - step;
        if (parts.compact)
        {
            const int middle = plate.y + plate.height / 2;
            canvas.drawLine({plate.x - step, middle - half},
                            {plate.x - step, middle + half},
                            faded(PLATE, strength), 1);
        }
        else
        {
            const int middle = plate.x + plate.width / 2;
            canvas.drawLine({middle - half, foot + step},
                            {middle + half, foot + step},
                            faded(PLATE, strength), 1);
        }
    }
    canvas.drawText(NEXT_LABEL, parts.caption, draw::TextSize::Tiny,
                    draw::Align::Left, faded(CHALK, strength),
                    draw::Weight::SemiBold);
}

// Draws what the lamp shows of what an enemy will do, from playtest 7 on a
// plate of its own captioned "Next move", under the panel of what's true
// now, but once it's moved: its kind and number in words, and under them
// its move's name and parts, in Tiny spans, and how many times an attack
// lands, from Part 5's review on the lines the layout found room for
void drawIntention(draw::Canvas& canvas, const Scene& scene,
                   const EnemyParts& parts, std::size_t place, int strength)
{
    const ShownEnemy& enemy = scene.shown.enemies[place];
    const rules::Intention& intention = enemy.intention;
    const draw::Box& words = parts.intention;
    const draw::TextSize textSize =
        parts.compact ? draw::TextSize::Small : draw::TextSize::Medium;

    // What's done is done, and isn't next
    if (enemy.moved)
    {
        canvas.drawText("Done", words, textSize, draw::Align::Left,
                        faded(HIDDEN, strength), draw::Weight::Light);
        return;
    }
    if (!intention.acts || !intention.kind.has_value())
    {
        drawNextPlate(canvas, parts, strength);
        canvas.drawText(intention.acts ? "Hidden" : "Won't act", words,
                        textSize, draw::Align::Left, faded(HIDDEN, strength),
                        draw::Weight::Light);
        return;
    }
    const rules::MoveKind kind = *intention.kind;
    std::string text = kindWord(kind);
    if (intention.amount.has_value())
    {
        text += " " + std::to_string(*intention.amount);
    }

    // The move's name and parts, in Tiny lines of spans, each piece in its
    // color, and how many times it hits, all on the plate
    drawNextPlate(canvas, parts, strength);
    canvas.drawText(text, words, textSize, draw::Align::Left,
                    faded(colorOf(kind), strength), draw::Weight::SemiBold);
    const std::vector<std::string> pieces =
        nextMoveOf(scene, place).pieces;
    int y = parts.partsTop;
    for (const PartLine& line : parts.lines)
    {
        std::vector<draw::Span> spans;
        for (const PartPiece& piece : line)
        {
            spans.push_back({piece.text,
                             faded(pieceColor(pieces[piece.piece],
                                              piece.piece == 0),
                                   strength)});
        }
        canvas.drawSpans(spans, {parts.left, y, parts.width, PART_ROW},
                         draw::TextSize::Tiny, draw::Align::Left);
        y += PART_ROW;
    }
    if (parts.hits)
    {
        const int hits = intention.hits.value_or(1);
        canvas.drawText(hits == 2 ? "hits twice"
                                  : "hits " + std::to_string(hits) +
                                        " times",
                        {parts.left, y, parts.width, PART_ROW},
                        draw::TextSize::Tiny, draw::Align::Left,
                        faded(DAMAGE, strength), draw::Weight::SemiBold);
    }
}

// Draws the tab on the top edge of a new arrival's panel
void drawArrivedTab(draw::Canvas& canvas, const draw::Box& panel)
{
    const int width = canvas.lineWidth(ARRIVED_LABEL, draw::TextSize::Tiny,
                                       draw::Weight::SemiBold) +
                      12;
    const draw::Box tab = {panel.x + panel.width - width - 8, panel.y - 12,
                           width, 22};
    canvas.fillBox(tab, LEATHER_LIFTED);
    canvas.outlineBox(tab, BRASS, 1);
    canvas.drawText(ARRIVED_LABEL, tab, draw::TextSize::Tiny,
                    draw::Align::Center, TEXT, draw::Weight::SemiBold);
}

}

EnemyParts enemyPartsNow(const Scene& scene, std::size_t place)
{
    const draw::Point offset = enemyOffset(scene, place);
    const draw::Box box = moved(enemyBox(scene.shown, place, scene.now),
                                offset.x, offset.y);
    return enemyParts(box, compactNow(scene),
                      scene.shown.enemies[place].statuses,
                      nextMoveOf(scene, place));
}

int enemyAt(const Scene& scene, draw::Point point)
{
    const std::vector<std::size_t> places = onTable(scene.shown, scene.now);
    for (std::size_t at = places.size(); at-- > 0;)
    {
        if (enemyPartsNow(scene, places[at]).box.contains(point))
        {
            return static_cast<int>(places[at]);
        }
    }
    return -1;
}

void drawEnemyPanels(draw::Canvas& canvas, const Scene& scene)
{
    for (const std::size_t place : onTable(scene.shown, scene.now))
    {
        const ShownEnemy& enemy = scene.shown.enemies[place];
        const EnemyParts parts = enemyPartsNow(scene, place);
        const int strength = enemyStrength(scene, place);
        const bool target =
            place < scene.targets.size() && scene.targets[place];
        const bool aimed = scene.aimed == static_cast<int>(place);
        const draw::Color edge =
            aimed ? LIGHT : (target ? BRASS : PANEL_EDGE);
        if (aimed)
        {
            canvas.fillBox(parts.box, faded(LIGHT, AIMED_WASH));
        }
        canvas.fillBox(parts.panel, faded(PANEL, strength));
        canvas.outlineBox(parts.panel, faded(edge, strength),
                          target ? 3 : 1);
        if (enemy.arrived && alive(enemy) && strength == 1000)
        {
            drawArrivedTab(canvas, parts.panel);
        }
        canvas.drawText(
            capitalized(words::enemyName(scene.view, static_cast<int>(place),
                                         scene.catalog)),
            parts.name, draw::TextSize::Small, draw::Align::Left,
            faded(TEXT, strength), draw::Weight::SemiBold);
        drawHealth(canvas, parts, enemy, strength);
        drawGuard(canvas, parts, enemy, strength);
        for (const Chip& chip : parts.chips)
        {
            drawStatusChip(canvas, chip.box, chip.status,
                           enemy.statuses[chip.status]);
        }

        // From Part 5's review, a short panel with no room for every chip
        // says how many more there are, and pointing at that says what
        if (parts.hidden > 0)
        {
            canvas.drawText(moreWords(parts.hidden), parts.more,
                            draw::TextSize::Tiny, draw::Align::Left, TEXT,
                            draw::Weight::SemiBold);
        }
        if (!scene.shown.over && alive(enemy))
        {
            drawIntention(canvas, scene, parts, place, strength);
        }

        // From playtest 7, the enemy a card is aimed at is lit all round,
        // so it's plain where the blow will land
        if (aimed)
        {
            const draw::Box& box = parts.box;
            canvas.outlineBox({box.x - 4, box.y - 4, box.width + 8,
                               box.height + 8},
                              LIGHT, 4);
        }
    }
}

std::vector<Tip> enemyTips(const Scene& scene)
{
    std::vector<Tip> tips;
    for (const std::size_t place : onTable(scene.shown, scene.now))
    {
        const ShownEnemy& enemy = scene.shown.enemies[place];
        if (!alive(enemy))
        {
            continue;
        }
        const EnemyParts parts = enemyPartsNow(scene, place);
        const int at = static_cast<int>(place);
        if (!scene.shown.over)
        {
            // From playtest 7, the plate under the panel, and from Part 5's
            // review, all of it, as the layout that draws it says
            tips.push_back({Tip::Kind::Intention, at, rules::Status::Might,
                            parts.plate, parts.plate});
        }
        for (const Chip& chip : parts.chips)
        {
            tips.push_back({Tip::Kind::Status, at, chip.status, chip.box,
                            parts.panel});
        }
        if (parts.hidden > 0)
        {
            tips.push_back({Tip::Kind::MoreStatuses, at, parts.firstHidden,
                            parts.more, parts.panel});
        }
    }
    return tips;
}

}
