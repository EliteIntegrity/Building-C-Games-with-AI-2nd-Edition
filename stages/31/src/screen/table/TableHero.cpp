// How the card table draws the caver's side: the bar along the top, but
// for its lamp, and from the look survey's Job 2, the caver's slim block of
// words and what's under its feet, with the damage to come marked on its
// health, as TableDraw.h says.
#include <algorithm>   // std::min, std::max and std::clamp, for the bar
#include <string>      // std::string, for the block's lines
#include "Icons.h"
#include "screen/Palette.h"
#include "TableDraw.h"
#include "TableLamp.h"
#include "rules/Effect.h"
#include "rules/Fight.h"

namespace screen::table
{

namespace
{

// From the look survey's Job 2: how strong the dark behind the caver's
// block and what's under its feet is, in thousandths of the panel's, so
// they read over the lit cave, and how wide the Stamina's words are, before
// its pips
constexpr int BACKING = 700;
constexpr int STAMINA_WORDS = 112;

// From the look survey's Job 6: the health the attacks shown would take, on
// the caver's red health bar, a darker red, between its health and the
// dark of what's gone, so the words read on it as on the rest
constexpr draw::Color MARKED = {104, 34, 32};

// From playtest 11: the dark the caver's health words are edged in, a unit
// all round, wherever the mark's line comes within a unit of them, so each
// letter stands apart from the line and the words read whole over it
constexpr draw::Color WORDS_EDGE = {20, 14, 12};

// The rows of the block's lists: the finds, and then the Gear in play,
// each under a heading, as far down as there's room. The Light, Guard,
// Stamina and health go with them, as things on the caver's side and the
// bar that can be explained
std::vector<Tip> listTips(const Scene& scene)
{
    std::vector<Tip> tips;
    int y = HERO_LIST_TOP + HERO_ROW;
    for (std::size_t place = 0; place < scene.shown.finds.size(); ++place)
    {
        if (y + HERO_ROW > HERO_LIST_BOTTOM)
        {
            return tips;
        }
        const draw::Box row = {HERO_NAME.x, y, HERO_WIDTH, HERO_ROW};
        tips.push_back({Tip::Kind::Find, static_cast<int>(place),
                        rules::Status::Might, row, row});
        y += HERO_ROW;
    }
    if (scene.shown.finds.empty())
    {
        y += HERO_ROW;
    }
    y += HERO_ROW + 6;
    for (std::size_t place = 0; place < scene.shown.inPlay.size(); ++place)
    {
        if (y + HERO_ROW > HERO_LIST_BOTTOM)
        {
            return tips;
        }
        const draw::Box row = {HERO_NAME.x, y, HERO_WIDTH, HERO_ROW};
        tips.push_back({Tip::Kind::Gear, static_cast<int>(place),
                        rules::Status::Might, row, row});
        y += HERO_ROW;
    }
    return tips;
}

// Draws a row of one of the block's lists: a find's or a Gear's name
void drawListRow(draw::Canvas& canvas, const draw::Box& row,
                 const std::string& text, bool dim, int glow)
{
    if (glow > 0)
    {
        canvas.fillBox(row, faded(BRASS, glow / 3));
    }
    canvas.drawText(text, row, draw::TextSize::Small, draw::Align::Left,
                    dim ? DIM : TEXT, draw::Weight::Light);
}

// From the look survey's Job 2: where the Gear in play's heading goes in
// the caver's block, under its finds
int gearTopOf(const Shown& shown)
{
    int top = HERO_LIST_TOP +
              HERO_ROW * static_cast<int>(shown.finds.size() + 1);
    top += shown.finds.empty() ? HERO_ROW : 0;
    return top + 6;
}

// From the look survey's Job 2: how far down the caver's block reaches,
// past its last row, so what's behind it is no bigger than its words
int blockFoot(const Scene& scene, const std::vector<Tip>& rows)
{
    int foot = gearTopOf(scene.shown) + HERO_ROW;
    for (const Tip& row : rows)
    {
        foot = std::max(foot, row.box.y + row.box.height);
    }
    return std::min(foot, HERO_LIST_BOTTOM) + 6;
}

// From the look survey's Job 2: draws the caver's slim block at the top
// left, with no more behind it than its words need: its Stamina, with its
// pips, its finds, with a find that wakes glowing, and the Gear in play
void drawHeroBlock(draw::Canvas& canvas, const Scene& scene)
{
    const Shown& shown = scene.shown;
    const std::vector<Tip> rows = listTips(scene);
    canvas.fillBox({HERO_AREA.x, HERO_AREA.y, HERO_AREA.width,
                    blockFoot(scene, rows) - HERO_AREA.y},
                   faded(PANEL, BACKING));
    const draw::Box& stamina = HERO_STAMINA;
    canvas.drawText("Stamina " + std::to_string(shown.stamina),
                    {stamina.x, stamina.y, STAMINA_WORDS, stamina.height},
                    draw::TextSize::Small, draw::Align::Left,
                    shown.stamina > 0 ? STAMINA : DIM,
                    draw::Weight::SemiBold);
    drawPips(canvas,
             {stamina.x + STAMINA_WORDS + 4, stamina.y + 8,
              stamina.width - STAMINA_WORDS - 4, 12},
             rules::STAMINA_PER_TURN, shown.stamina, STAMINA);
    canvas.drawText("Finds", {HERO_NAME.x, HERO_LIST_TOP, HERO_WIDTH, 20},
                    draw::TextSize::Tiny, draw::Align::Left, BRASS,
                    draw::Weight::SemiBold);
    for (const Tip& row : rows)
    {
        const auto place = static_cast<std::size_t>(row.place);
        if (row.kind == Tip::Kind::Find)
        {
            const rules::Find& find = shown.finds[place];
            const rules::FindDef* def = scene.catalog.findFind(find.id);
            int glow = 0;
            for (const Beat& beat : scene.beats)
            {
                const int p = progressOf(beat, scene.now);
                if (p >= 0 && beat.event.kind == rules::EventKind::FindWoke &&
                    beat.event.amount == row.place)
                {
                    glow = 1000 - p;
                }
            }
            drawListRow(canvas, row.box,
                        (def != nullptr ? def->name : find.id) +
                            (find.broken ? " (broken)" : ""),
                        find.broken, glow);
        }
        else
        {
            const rules::CardDef* def =
                scene.catalog.findCard(shown.inPlay[place].id);
            drawListRow(canvas, row.box,
                        def != nullptr ? def->name : shown.inPlay[place].id,
                        false, 0);
        }
    }
    if (shown.finds.empty())
    {
        canvas.drawText("none", {HERO_NAME.x, HERO_LIST_TOP + HERO_ROW,
                                 HERO_WIDTH, HERO_ROW},
                        draw::TextSize::Small, draw::Align::Left, DIM,
                        draw::Weight::Light);
    }
    const int gearTop = gearTopOf(shown);
    if (gearTop + HERO_ROW <= HERO_LIST_BOTTOM)
    {
        canvas.drawText(shown.inPlay.empty() ? "Gear in play: none"
                                             : "Gear in play",
                        {HERO_NAME.x, gearTop, HERO_WIDTH, 20},
                        draw::TextSize::Tiny, draw::Align::Left, BRASS,
                        draw::Weight::SemiBold);
    }
}

// From the look survey's Job 2, as the first build's did: how much health
// the enemies' attacks shown would take from the caver as its turn ends,
// or -1 where no attack's number shows, as in the Dark. Its Bleed comes
// first, past its Guard, and its Exposed falls by one, so it adds to each
// hit only if there was more than one; then each attack whose number
// shows, as many times as it hits, its Guard taking them first. What the
// moves would change first, or what wakes as the turn ends, isn't foreseen
int damageShown(const Scene& scene)
{
    const Shown& shown = scene.shown;
    if (shown.over)
    {
        return -1;
    }
    const int exposedGone =
        shown.statuses.exposed == 1 ? rules::EXPOSED_MORE : 0;
    long long hits = 0;
    bool any = false;
    for (const std::size_t place : onTable(shown, scene.now))
    {
        const ShownEnemy& enemy = shown.enemies[place];
        const rules::Intention& move = enemy.intention;
        if (alive(enemy) && !enemy.moved && move.acts &&
            move.kind == rules::MoveKind::Attack && move.amount.has_value())
        {
            hits += static_cast<long long>(
                        std::max(*move.amount - exposedGone, 0)) *
                    std::max(move.hits.value_or(1), 1);
            any = true;
        }
    }
    if (!any)
    {
        return -1;
    }
    const long long bleed =
        std::clamp(shown.statuses.bleed, 0, std::max(shown.health, 0));
    const long long taken =
        bleed + std::max(hits - static_cast<long long>(shown.guard), 0LL);
    return static_cast<int>(std::min(taken, 1000000LL));
}

// From the look survey's Job 2: draws the caver's health as a bar under its
// feet, "X / Y health", outlined in damage's color while a hit shakes it,
// and from the first build, the stretch of it the enemies' shown attacks
// would take marked, from the look survey's Job 6 in a darker red on its
// red, with a line where it would end, and from playtest 11, where that
// line comes near the words, the words edged in WORDS_EDGE over it
void drawHeroHealth(draw::Canvas& canvas, const Scene& scene,
                    const draw::Box& bar, bool shaking)
{
    const Shown& shown = scene.shown;
    const std::string said = std::to_string(std::max(shown.health, 0)) +
                             " / " + std::to_string(shown.maxHealth) +
                             " health";
    const draw::TextSize size = draw::TextSize::Tiny;
    const draw::Weight weight = draw::Weight::SemiBold;
    canvas.fillBox(bar, HEALTH_LOST);
    const int most = shown.maxHealth > 0 ? shown.maxHealth : 1;
    const int left = std::clamp(shown.health, 0, most);
    const int end = bar.x + bar.width * left / most;
    canvas.fillBox({bar.x, bar.y, end - bar.x, bar.height}, HEALTH);
    const int damage = damageShown(scene);
    const int mark = damage >= 0 ? std::max(left - damage, 0) : left;
    bool crossed = false;
    if (mark < left)
    {
        const int from = bar.x + bar.width * mark / most;
        canvas.fillBox({from, bar.y, end - from, bar.height}, MARKED);
        canvas.fillBox({from - 1, bar.y, 2, bar.height}, TEXT);
        const int wide = canvas.lineWidth(said, size, weight);
        const int start = bar.x + (bar.width - wide) / 2;
        crossed = from + 2 > start && from - 2 < start + wide;
    }
    canvas.outlineBox(bar, shaking ? DAMAGE : PANEL_EDGE, shaking ? 2 : 1);
    for (int dx = -1; crossed && dx <= 1; ++dx)
    {
        for (int dy = -1; dy <= 1; ++dy)
        {
            if (dx != 0 || dy != 0)
            {
                canvas.drawText(said, moved(bar, dx, dy), size,
                                draw::Align::Center, WORDS_EDGE, weight);
            }
        }
    }
    canvas.drawText(said, bar, size, draw::Align::Center, TEXT, weight);
}

}

draw::Point heroOffset(const Scene& scene)
{
    draw::Point offset;
    for (const Beat& beat : scene.beats)
    {
        // From Chapter 30, at the pace its beat plays at
        const Ms since = scene.now - beat.start;
        const Ms shake = atPace(SHAKE, beat.pace);
        if (beat.event.kind == rules::EventKind::Damaged &&
            beat.event.who == rules::HERO && since >= 0 && since < shake &&
            beat.event.amount + beat.event.blocked > 0)
        {
            const int left = static_cast<int>(shake - since);
            const int side = (since * 100 / beat.pace / 45) % 2 == 0 ? 1 : -1;
            offset.x += side * SHAKE_DISTANCE * left / static_cast<int>(shake);
        }
    }
    return offset;
}

void drawBar(draw::Canvas& canvas, const Scene& scene)
{
    canvas.fillBox({0, 0, draw::SCREEN_WIDTH, 52}, PANEL);
    canvas.drawText("Turn " + std::to_string(scene.shown.turn), TURN_AREA,
                    draw::TextSize::Medium, draw::Align::Left, TEXT,
                    draw::Weight::SemiBold);

    // The lamp, in its own file from the look survey's seams
    drawLamp(canvas, scene, LIGHT_AREA);

    // The note, in up to two Tiny lines
    const std::vector<std::string> lines =
        canvas.wrapText(scene.note, NOTE_AREA.width, draw::TextSize::Tiny,
                        draw::Weight::Light);
    int y = NOTE_AREA.y + (lines.size() > 1 ? 2 : 12);
    for (std::size_t line = 0; line < lines.size() && line < 2; ++line)
    {
        canvas.drawText(lines[line], {NOTE_AREA.x, y, NOTE_AREA.width, 20},
                        draw::TextSize::Tiny, draw::Align::Left, DIM,
                        draw::Weight::Light);
        y += 20;
    }
    drawTableButton(canvas, scene, LOG_BUTTON, "Fight Log", true);
}

void drawHero(draw::Canvas& canvas, const Scene& scene)
{
    // From the look survey's Job 2, the caver's words are in a slim block
    // at the top left, and its health, Guard and statuses under its feet
    drawHeroBlock(canvas, scene);
    const Shown& shown = scene.shown;
    const draw::Point offset = heroOffset(scene);
    const UnderFeet feet = heroFeet(shown.statuses);
    canvas.fillBox(moved(feet.panel, offset.x, 0), faded(PANEL, BACKING));
    drawHeroHealth(canvas, scene, moved(feet.health, offset.x, 0),
                   offset.x != 0);

    // Its Guard, under its health, and its statuses after it
    const draw::Box guard = moved(feet.guard, offset.x, 0);
    const int size = guard.height - 4;
    drawGuardIcon(canvas, {guard.x, guard.y + 2, size, size});
    canvas.drawText("Guard " + std::to_string(shown.guard),
                    {guard.x + size + 6, guard.y, guard.width - size - 6,
                     guard.height},
                    draw::TextSize::Small, draw::Align::Left,
                    shown.guard > 0 ? GUARD : DIM, draw::Weight::SemiBold);
    for (const Chip& chip : feet.chips)
    {
        drawStatusChip(canvas, moved(chip.box, offset.x, 0), chip.status,
                       shown.statuses[chip.status]);
    }
    if (feet.hidden > 0)
    {
        canvas.drawText(moreWords(feet.hidden),
                        moved(feet.more, offset.x, 0), draw::TextSize::Tiny,
                        draw::Align::Left, TEXT, draw::Weight::SemiBold);
    }
}

std::vector<Tip> heroTips(const Scene& scene)
{
    std::vector<Tip> tips = listTips(scene);
    const UnderFeet feet = heroFeet(scene.shown.statuses);
    for (const Chip& chip : feet.chips)
    {
        tips.push_back({Tip::Kind::Status, rules::HERO, chip.status,
                        chip.box, chip.box});
    }
    if (feet.hidden > 0)
    {
        tips.push_back({Tip::Kind::MoreStatuses, rules::HERO,
                        feet.firstHidden, feet.more, feet.panel});
    }
    const rules::Status none = rules::Status::Might;
    tips.push_back(
        {Tip::Kind::Light, rules::HERO, none, LIGHT_AREA, LIGHT_AREA});
    tips.push_back(
        {Tip::Kind::Guard, rules::HERO, none, HERO_GUARD, HERO_GUARD});
    tips.push_back(
        {Tip::Kind::Stamina, rules::HERO, none, HERO_STAMINA, HERO_STAMINA});
    tips.push_back(
        {Tip::Kind::Health, rules::HERO, none, HERO_HEALTH, HERO_HEALTH});
    return tips;
}

}
