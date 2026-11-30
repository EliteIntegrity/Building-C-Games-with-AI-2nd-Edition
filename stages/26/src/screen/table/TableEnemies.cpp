// How the card table draws the enemies: their panels, health, statuses,
// intentions and arrivals, as TableDraw.h says.
#include <string>    // std::string, for an enemy's lines
#include "Icons.h"
#include "screen/Palette.h"
#include "TableDraw.h"
#include "screen/EnemyName.h"
#include "screen/PartText.h"
#include "screen/Pictures.h"

namespace screen::table
{

namespace
{

// The step from one Tiny line of an intention's parts to the next
constexpr int TINY_ROW = 18;

// What the tab on a new arrival's box says
constexpr const char* ARRIVED_LABEL = "Arrived";

// From playtest 4: what the tab on an intention's plate says, so nobody
// takes what an enemy means to do for what's happening now
constexpr const char* NEXT_LABEL = "Next";

// From playtest 4: the plate an intention sits on, darker than its panel,
// and its tab's face
constexpr draw::Color PLATE = {8, 7, 10, 170};
constexpr draw::Color TAB = {24, 22, 26};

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

// Where an enemy's statuses start in its panel, at its foot: a row of
// them, which holds four, and any more go on below it
int statusTop(const EnemyParts& parts)
{
    return parts.panel.y + parts.panel.height - 4 - (CHIP_HEIGHT + 4);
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

// Draws an enemy's health as a bar, with its numbers on it, and its Guard
// to the right of its name, when it has any
void drawHealth(draw::Canvas& canvas, const EnemyParts& parts,
                const ShownEnemy& enemy, int strength)
{
    const draw::Box& bar = parts.health;
    canvas.fillBox(bar, faded(HEALTH_LOST, strength));
    const int most = enemy.maxHealth > 0 ? enemy.maxHealth : 1;
    const int left = enemy.health > 0 ? enemy.health : 0;
    canvas.fillBox({bar.x, bar.y, bar.width * left / most, bar.height},
                   faded(HEALTH, strength));
    canvas.drawText(std::to_string(left) + " / " +
                        std::to_string(enemy.maxHealth),
                    bar, draw::TextSize::Tiny, draw::Align::Center,
                    faded(TEXT, strength), draw::Weight::SemiBold);
    if (enemy.guard > 0)
    {
        const draw::Box& name = parts.name;
        const draw::Box shield = {name.x + name.width - 58, name.y + 2,
                                  22, 22};
        drawGuardIcon(canvas, shield);
        canvas.drawText(std::to_string(enemy.guard),
                        {shield.x + 26, name.y, 32, name.height},
                        draw::TextSize::Small, draw::Align::Left,
                        faded(GUARD, strength), draw::Weight::SemiBold);
    }
}

// From playtest 4: draws the plate an intention sits on, from the top of
// its row down to this height, a little darker than the panel and edged in
// its kind's color, with a tab on its top edge saying "Next", so it reads
// as what comes next, and never as what's happening now
void drawNextPlate(draw::Canvas& canvas, const EnemyParts& parts,
                   int bottom, draw::Color color, int strength)
{
    const draw::Box& row = parts.intention;
    const draw::Box plate = {parts.left - 4, row.y - 2, parts.width + 8,
                             bottom - row.y + 4};
    canvas.fillBox(plate, faded(PLATE, strength));
    canvas.outlineBox(plate, faded(color, strength * 11 / 20), 1);
    const int width = canvas.lineWidth(NEXT_LABEL, draw::TextSize::Tiny,
                                       draw::Weight::SemiBold) +
                      12;
    const draw::Box tab = {plate.x + 8, plate.y - 9, width, 16};
    canvas.fillBox(tab, faded(TAB, strength));
    canvas.outlineBox(tab, faded(color, strength * 3 / 4), 1);
    canvas.drawText(NEXT_LABEL, tab, draw::TextSize::Tiny,
                    draw::Align::Center, faded(color, strength),
                    draw::Weight::SemiBold);
}

// Draws what the lamp shows of what an enemy will do, from playtest 4 on
// a plate of its own with a Next tab, but once it's moved: its icon, its
// kind and number, and under them its move's name and parts, in Tiny
// spans, and how many times an attack lands
void drawIntention(draw::Canvas& canvas, const Scene& scene,
                   const EnemyParts& parts, std::size_t place, int strength)
{
    const ShownEnemy& enemy = scene.shown.enemies[place];
    const rules::Intention& intention = enemy.intention;
    const draw::Box& row = parts.intention;
    const int size = row.height - 6;
    const draw::Box iconBox = {row.x, row.y + 3, size, size};
    const draw::Box words = {row.x + size + 10, row.y,
                             row.width - size - 10, row.height};
    const draw::TextSize textSize =
        parts.compact ? draw::TextSize::Small : draw::TextSize::Medium;
    const int rowBottom = row.y + row.height;

    // What's done is done, and isn't next
    if (enemy.moved)
    {
        drawIntentionIcon(canvas, iconBox, IntentionIcon::WontAct,
                          strength);
        canvas.drawText("Done", words, textSize, draw::Align::Left,
                        faded(HIDDEN, strength), draw::Weight::Light);
        return;
    }
    if (!intention.acts || !intention.kind.has_value())
    {
        drawNextPlate(canvas, parts, rowBottom, HIDDEN, strength);
        drawIntentionIcon(canvas, iconBox,
                          intention.acts ? IntentionIcon::Hidden
                                         : IntentionIcon::WontAct,
                          strength);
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

    // The move's name and parts, packed into Tiny lines of spans, and how
    // many times it hits, all on the plate
    const rules::EnemyView seen = {enemy.id, enemy.health, enemy.maxHealth,
                                   enemy.guard, intention, enemy.statuses};
    const std::vector<std::string> pieces =
        intentionParts(seen, scene.view, scene.catalog);
    std::vector<draw::Span> spans;
    for (std::size_t piece = 0; piece < pieces.size(); ++piece)
    {
        spans.push_back({(piece == 0 ? "" : " ") + pieces[piece],
                         faded(pieceColor(pieces[piece], piece == 0),
                               strength)});
    }
    const std::vector<std::vector<draw::Span>> lines =
        canvas.wrapSpans(spans, parts.width, draw::TextSize::Tiny);
    std::string hits;
    if (intention.hits.has_value() && *intention.hits > 1)
    {
        hits = *intention.hits == 2
                   ? "hits twice"
                   : "hits " + std::to_string(*intention.hits) + " times";
    }
    const int rows = static_cast<int>(lines.size()) + (hits.empty() ? 0 : 1);
    drawNextPlate(canvas, parts,
                  rows > 0 ? parts.partsTop + rows * TINY_ROW : rowBottom,
                  colorOf(kind), strength);

    drawIntentionIcon(canvas, iconBox, iconOf(kind), strength);
    canvas.drawText(text, words, textSize, draw::Align::Left,
                    faded(colorOf(kind), strength), draw::Weight::SemiBold);
    int y = parts.partsTop;
    for (const std::vector<draw::Span>& line : lines)
    {
        canvas.drawSpans(line, {parts.left, y, parts.width, TINY_ROW},
                         draw::TextSize::Tiny, draw::Align::Left);
        y += TINY_ROW;
    }
    if (!hits.empty())
    {
        canvas.drawText(hits, {parts.left, y, parts.width, TINY_ROW},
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
    return enemyParts(box, compactNow(scene));
}

draw::Point enemyOffset(const Scene& scene, std::size_t place)
{
    draw::Point offset;
    for (const Beat& beat : scene.beats)
    {
        const int p = progressOf(beat, scene.now);
        if (p < 0 || beat.event.who != static_cast<int>(place))
        {
            continue;
        }
        const Ms since = scene.now - beat.start;
        switch (beat.event.kind)
        {
        case rules::EventKind::Damaged:
            if (since < SHAKE && beat.event.amount + beat.event.blocked > 0)
            {
                const int left = static_cast<int>(SHAKE - since);
                const int side = (since / 45) % 2 == 0 ? 1 : -1;
                offset.x +=
                    side * SHAKE_DISTANCE * left / static_cast<int>(SHAKE);
            }
            break;
        case rules::EventKind::Arrived:
            offset.y -= ARRIVE_DROP * (1000 - p) / 1000;
            break;
        default:
            break;
        }
    }
    return offset;
}

int enemyStrength(const Scene& scene, std::size_t place)
{
    int strength = 1000;
    for (const Beat& beat : scene.beats)
    {
        const int p = progressOf(beat, scene.now);
        if (p < 0 || beat.event.who != static_cast<int>(place))
        {
            continue;
        }
        if (beat.event.kind == rules::EventKind::Arrived)
        {
            strength = p;
        }
        else if (beat.event.kind == rules::EventKind::Died)
        {
            strength = 1000 - p;
        }
    }
    const ShownEnemy& enemy = scene.shown.enemies[place];
    if (!alive(enemy) && strength == 1000)
    {
        strength = 0;   // fallen, once its beat is done
    }
    return strength;
}

draw::Point figureLunge(const Scene& scene, std::size_t place)
{
    draw::Point lunge;
    const int at = static_cast<int>(place);
    for (const Beat& beat : scene.beats)
    {
        // It leans toward the caver as it moves, and lunges as its blow
        // crosses the table
        const int p = progressOf(beat, scene.now);
        if (p >= 0 && beat.event.kind == rules::EventKind::EnemyMoved &&
            beat.event.who == at)
        {
            lunge.x -= LUNGE * (p < 500 ? p : 1000 - p) * 2 / 1000;
        }
        if (isBlow(beat.event) && beat.event.by == at)
        {
            lunge.x -= BLOW_LUNGE * blowLean(beat, scene.now) / 1000;
        }
    }
    return lunge;
}

draw::Box enemyFigureNow(const Scene& scene, std::size_t place)
{
    const ShownEnemy& enemy = scene.shown.enemies[place];
    draw::Box figure =
        figureBox(enemyPartsNow(scene, place).figure, enemy.maxHealth);
    const draw::Point lunge = figureLunge(scene, place);
    figure = moved(figure, lunge.x, lunge.y);

    // An arriving enemy drops in from above the screen
    for (const Beat& beat : scene.beats)
    {
        const int p = progressOf(beat, scene.now);
        if (p >= 0 && beat.event.kind == rules::EventKind::Arrived &&
            beat.event.who == static_cast<int>(place))
        {
            figure.y -= FIGURE_DROP * (1000 - p) / 1000;
        }
    }

    // A falling enemy shrinks into the floor where it stood
    if (!alive(enemy))
    {
        const int side = figure.height * enemyStrength(scene, place) / 1000;
        figure = {figure.x + (figure.width - side) / 2,
                  figure.y + figure.height - side, side, side};
    }
    return figure;
}

void drawFigures(draw::Canvas& canvas, const Scene& scene)
{
    for (const std::size_t place : onTable(scene.shown, scene.now))
    {
        const draw::Box figure = enemyFigureNow(scene, place);
        if (figure.height > 0)
        {
            canvas.drawPicture(enemyPicture(scene.shown.enemies[place].id),
                               figure);
        }
    }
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
        canvas.fillBox(parts.panel, faded(PANEL, strength));
        canvas.outlineBox(parts.panel,
                          faded(target ? BRASS : PANEL_EDGE, strength),
                          target ? 3 : 1);
        if (enemy.arrived && alive(enemy) && strength == 1000)
        {
            drawArrivedTab(canvas, parts.panel);
        }
        canvas.drawText(
            capitalized(enemyName(scene.view, static_cast<int>(place),
                                  scene.catalog)),
            parts.name, draw::TextSize::Small, draw::Align::Left,
            faded(TEXT, strength), draw::Weight::SemiBold);
        drawHealth(canvas, parts, enemy, strength);
        if (!scene.shown.over && alive(enemy))
        {
            drawIntention(canvas, scene, parts, place, strength);
        }
        for (const Chip& chip :
             statusChips(enemy.statuses, {parts.left, statusTop(parts)},
                         parts.width))
        {
            drawStatusChip(canvas, chip.box, chip.status,
                           enemy.statuses[chip.status]);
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
            const draw::Box area = {parts.intention.x, parts.intention.y,
                                    parts.intention.width,
                                    statusTop(parts) - parts.intention.y};
            tips.push_back({Tip::Kind::Intention, at, rules::Status::Might,
                            area, parts.panel});
        }
        for (const Chip& chip :
             statusChips(enemy.statuses, {parts.left, statusTop(parts)},
                         parts.width))
        {
            tips.push_back({Tip::Kind::Status, at, chip.status, chip.box,
                            parts.panel});
        }
    }
    return tips;
}

}
