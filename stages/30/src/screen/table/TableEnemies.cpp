// How the card table draws the enemies: from the look survey's Job 2, each
// one's name over its head, its health, Guard and statuses under its feet,
// where its next move goes, over its name, arrivals, and from playtest 7
// the enemy a card is aimed at, as TableDraw.h says.
#include <string>    // std::string, for an enemy's lines
#include "Icons.h"
#include "screen/Palette.h"
#include "TableBubble.h"
#include "TableDraw.h"
#include "words/Words.h"

namespace screen::table
{

namespace
{

// What the tab under a new arrival's name says
constexpr const char* ARRIVED_LABEL = "Arrived";

// From playtest 7: how strong the lamp's wash over the enemy a card is
// aimed at is, in thousandths
constexpr int AIMED_WASH = 130;

// From the look survey's Job 2: how strong the dark behind an enemy's name
// and what's under its feet is, in thousandths of the panel's, so they read
// over the lit cave, and how far it reaches past the name's words
constexpr int BACKING = 700;
constexpr int NAME_MARGIN = 6;

// The text with a capital at its start, as a name on its own is shown
std::string capitalized(std::string text)
{
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
    {
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    }
    return text;
}

// The ids of the enemies on the table now, in order, and where the one at
// this place is among them, or past their end if it isn't on the table
std::vector<std::string> rowNow(const Scene& scene, std::size_t place,
                                std::size_t& at)
{
    const std::vector<std::size_t> places = onTable(scene.shown, scene.now);
    std::vector<std::string> row;
    at = places.size();
    for (std::size_t one = 0; one < places.size(); ++one)
    {
        row.push_back(scene.shown.enemies[places[one]].id);
        at = places[one] == place ? one : at;
    }
    return row;
}

// Draws an enemy's health as a bar under its feet, from the look survey's
// Job 6 in health's red, as the first build's is, with its numbers on it,
// from playtest 7 as the caver's are, "X / Y health", or only "X / Y"
// where its bar has no room for the word
void drawHealth(draw::Canvas& canvas, const EnemyParts& parts,
                const ShownEnemy& enemy, int strength)
{
    const draw::Box& bar = parts.health;
    canvas.fillBox(bar, faded(HEALTH_LOST, strength));
    const int most = enemy.maxHealth > 0 ? enemy.maxHealth : 1;
    const int left = enemy.health > 0 ? enemy.health : 0;
    canvas.fillBox({bar.x, bar.y, bar.width * left / most, bar.height},
                   faded(HEALTH, strength));
    canvas.outlineBox(bar, faded(PANEL_EDGE, strength), 1);
    const std::string numbers =
        std::to_string(left) + " / " + std::to_string(enemy.maxHealth);
    const std::string said = numbers + " health";
    const bool fits = canvas.lineWidth(said, draw::TextSize::Tiny,
                                       draw::Weight::SemiBold) <= bar.width;
    canvas.drawText(fits ? said : numbers, bar, draw::TextSize::Tiny,
                    draw::Align::Center, faded(TEXT, strength),
                    draw::Weight::SemiBold);
}

// From playtest 7: draws an enemy's Guard now, under its health bar, as the
// caver's is, "Guard 0" dimmed when it has none, so the Guard in its next
// move, over its head, is never taken for it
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

// From the look survey's Job 2: draws an enemy's name over its head, in the
// middle of its place, on a dark of its own, so it reads over the cave
void drawName(draw::Canvas& canvas, const Scene& scene, std::size_t place,
              const EnemyParts& parts, int strength)
{
    const std::string name = capitalized(words::enemyName(
        scene.view, static_cast<int>(place), scene.catalog));
    const int wide = canvas.lineWidth(name, draw::TextSize::Small,
                                      draw::Weight::SemiBold) +
                     2 * NAME_MARGIN;
    const draw::Box& row = parts.name;
    canvas.fillBox({row.x + (row.width - wide) / 2, row.y, wide, row.height},
                   faded(PANEL, strength * BACKING / 1000));
    canvas.drawText(name, row, draw::TextSize::Small, draw::Align::Center,
                    faded(TEXT, strength), draw::Weight::SemiBold);
}

// From the look survey's seams: the box an enemy's next move goes in, and
// where its rows go inside it, as the layout put them in its parts: from
// the look survey's Job 2, over its name, with its tail down toward it
BubbleBox bubbleBoxOf(const EnemyParts& parts)
{
    return {parts.plate, parts.caption, parts.intention, parts.partsTop,
            parts.left, parts.width, parts.lines, parts.hits};
}

// Draws the tab under a new arrival's name, from the look survey's Job 2
// in the middle of its place
void drawArrivedTab(draw::Canvas& canvas, const draw::Box& row)
{
    const int width = canvas.lineWidth(ARRIVED_LABEL, draw::TextSize::Tiny,
                                       draw::Weight::SemiBold) +
                      12;
    const draw::Box tab = {row.x + (row.width - width) / 2, row.y, width,
                           row.height};
    canvas.fillBox(tab, LEATHER_LIFTED);
    canvas.outlineBox(tab, BRASS, 1);
    canvas.drawText(ARRIVED_LABEL, tab, draw::TextSize::Tiny,
                    draw::Align::Center, TEXT, draw::Weight::SemiBold);
}

// The places of the enemies on the table now, those standing further back
// first, as they're drawn, each row from left to right
std::vector<std::size_t> backFirst(const Scene& scene)
{
    std::vector<std::size_t> back;
    std::vector<std::size_t> front;
    for (const std::size_t place : onTable(scene.shown, scene.now))
    {
        (enemyPartsNow(scene, place).back ? back : front).push_back(place);
    }
    back.insert(back.end(), front.begin(), front.end());
    return back;
}

}

EnemyParts enemyPartsNow(const Scene& scene, std::size_t place)
{
    std::size_t at = 0;
    const std::vector<std::string> row = rowNow(scene, place, at);
    if (at >= row.size())
    {
        return {};
    }
    const ShownEnemy& enemy = scene.shown.enemies[place];
    return enemyParts(row, at,
                      {enemy.statuses, enemy.guard, nextMoveOf(scene, place),
                       enemyOffset(scene, place)});
}

int enemyAt(const Scene& scene, draw::Point point)
{
    // The one drawn last where two are, as those further back are drawn
    // first. From Part 6's review, a creature's painted figure comes before
    // any slot, so a wide figure's edge over its narrow neighbor's empty
    // slot is the wide one's, and the slots take the clicks in the gaps
    const std::vector<std::size_t> places = backFirst(scene);
    for (const bool painted : {true, false})
    {
        for (std::size_t at = places.size(); at-- > 0;)
        {
            const EnemyParts parts = enemyPartsNow(scene, places[at]);
            if ((painted ? parts.figure : parts.box).contains(point))
            {
                return static_cast<int>(places[at]);
            }
        }
    }
    return -1;
}

void drawEnemyPanels(draw::Canvas& canvas, const Scene& scene)
{
    for (const std::size_t place : backFirst(scene))
    {
        const ShownEnemy& enemy = scene.shown.enemies[place];
        const EnemyParts parts = enemyPartsNow(scene, place);
        const int strength = enemyStrength(scene, place);
        const bool target =
            place < scene.targets.size() && scene.targets[place];
        const bool aimed = scene.aimed == static_cast<int>(place);
        if (aimed)
        {
            canvas.fillBox(parts.box, faded(LIGHT, AIMED_WASH));
        }
        if (target)
        {
            canvas.outlineBox(parts.box, faded(BRASS, strength), 3);
        }
        drawName(canvas, scene, place, parts, strength);
        if (enemy.arrived && alive(enemy) && strength == 1000)
        {
            drawArrivedTab(canvas, parts.tab);
        }

        // What's true of it now, under its feet, on a dark of its own
        canvas.fillBox(parts.panel, faded(PANEL, strength * BACKING / 1000));
        drawHealth(canvas, parts, enemy, strength);
        drawGuard(canvas, parts, enemy, strength);
        for (const Chip& chip : parts.chips)
        {
            drawStatusChip(canvas, chip.box, chip.status,
                           enemy.statuses[chip.status]);
        }

        // From Part 5's review, with no room for every chip, it says how
        // many more there are, and pointing at that says what
        if (parts.hidden > 0)
        {
            canvas.drawText(moreWords(parts.hidden), parts.more,
                            draw::TextSize::Tiny, draw::Align::Left, TEXT,
                            draw::Weight::SemiBold);
        }
        if (!scene.shown.over && alive(enemy))
        {
            drawNextMove(canvas, scene, place, bubbleBoxOf(parts),
                         strength);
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
            // From playtest 7, the plate, from Part 5's review all of it,
            // as the layout that draws it says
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
