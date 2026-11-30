// How the card table draws the caver's side: the bar along the top, the
// caver's panel, the piles and the buttons, as TableDraw.h says.
#include <string>    // std::string, for the panel's lines
#include "Icons.h"
#include "screen/Buttons.h"
#include "screen/Palette.h"
#include "TableDraw.h"
#include "rules/Effect.h"
#include "rules/Fight.h"
#include "words/Words.h"

namespace screen::table
{

namespace
{

// From Chapter 28: the lamp's two rows in the bar, its Light and pips over
// the bands' labels, and where those go: the Dark's at the left, the
// Bright's at the right, and the Dim's halfway between them, so they read
// from the least Light to the most, as the pips do
constexpr int LAMP_ROW = 26;
constexpr int BAND_ROW = 20;
constexpr int BAND_TOP = LIGHT_AREA.y + LAMP_ROW - 2;

// Draws a band's label in this box, lit if the Light is in that band, and
// dimmed if it isn't
void drawBand(draw::Canvas& canvas, rules::Visibility band,
              rules::Visibility in, const draw::Box& box, draw::Align align)
{
    const bool lit = band == in;
    canvas.drawText(words::bandLabel(band), box, draw::TextSize::Tiny, align,
                    lit ? LIGHT : DIM,
                    lit ? draw::Weight::SemiBold : draw::Weight::Light);
}

// Draws the lamp's three bands' labels under its Light, the one this Light
// is in lit, and the others dimmed, from Chapter 28, so where the Dark
// begins is never a guess
void drawBands(draw::Canvas& canvas, int light)
{
    using rules::Visibility;
    const auto width = [&canvas](Visibility band)
    {
        return canvas.lineWidth(words::bandLabel(band), draw::TextSize::Tiny,
                                draw::Weight::SemiBold);
    };
    const int end = LIGHT_AREA.x + LIGHT_AREA.width;
    const int left = LIGHT_AREA.x + width(Visibility::Dark);
    const int right = end - width(Visibility::Bright);
    const Visibility in = visibilityOf(light);
    drawBand(canvas, Visibility::Dark, in,
             {LIGHT_AREA.x, BAND_TOP, left - LIGHT_AREA.x, BAND_ROW},
             draw::Align::Left);
    drawBand(canvas, Visibility::Dim, in,
             {left, BAND_TOP, right - left, BAND_ROW}, draw::Align::Center);
    drawBand(canvas, Visibility::Bright, in,
             {right, BAND_TOP, end - right, BAND_ROW}, draw::Align::Right);
}

// Draws one of the table's buttons with this label, in the state the
// scene has it in, as Buttons.h draws every button: pressed while a press
// is on it, and from playtest 4, lit while it's pointed at and nothing's
// pressed or dragged
void drawButton(draw::Canvas& canvas, const Scene& scene,
                const draw::Box& box, const std::string& label,
                bool allowed)
{
    const bool pointed = scene.pointing && !scene.onCard &&
                         scene.pressed.empty() && !scene.dragging &&
                         box.contains(scene.pointer);
    screen::drawButton(canvas, box, label, draw::TextSize::Medium,
                       buttonState(allowed, scene.pressed == label,
                                   pointed));
}

// Draws a pile: a stack of card backs, its name, and how many it holds
void drawPile(draw::Canvas& canvas, const draw::Box& box,
              const std::string& name, std::size_t count)
{
    for (int back = 2; back >= 0; --back)
    {
        const draw::Box card = moved(box, back * 3, -back * 3);
        canvas.fillBox(card, count > 0 || back == 0 ? LEATHER : PANEL);
        canvas.outlineBox(card, back == 0 ? BRASS : BRASS_DULL, 1);
    }
    canvas.drawText(name, {box.x, box.y + 10, box.width, 26},
                    draw::TextSize::Small, draw::Align::Center, TEXT,
                    draw::Weight::SemiBold);
    canvas.drawText(std::to_string(count),
                    {box.x, box.y + 50, box.width, 50},
                    draw::TextSize::Huge, draw::Align::Center, TEXT,
                    draw::Weight::SemiBold);
}

// The rows of the panel's lists: the finds, and then the Gear in play,
// each under a heading, as far down as there's room. The Light, Guard,
// Stamina and health go with them, as things on the panel and the bar
// that can be explained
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

// Draws a row of one of the panel's lists: a find's or a Gear's name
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

}

draw::Point heroOffset(const Scene& scene)
{
    draw::Point offset;
    for (const Beat& beat : scene.beats)
    {
        const Ms since = scene.now - beat.start;
        if (beat.event.kind == rules::EventKind::Damaged &&
            beat.event.who == rules::HERO && since >= 0 && since < SHAKE &&
            beat.event.amount + beat.event.blocked > 0)
        {
            const int left = static_cast<int>(SHAKE - since);
            const int side = (since / 45) % 2 == 0 ? 1 : -1;
            offset.x += side * SHAKE_DISTANCE * left / static_cast<int>(SHAKE);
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

    // The lamp: its Light and a pip for each point, and from Chapter 28,
    // under them, where each band begins, the one it's in lit, which says
    // what it lets you see, so the Light is said alone, as in "Light 6"
    const int light = scene.shown.light;
    const std::string lamp = "Light " + std::to_string(light);
    canvas.drawText(lamp, {LIGHT_AREA.x, LIGHT_AREA.y - 2, 194, LAMP_ROW},
                    draw::TextSize::Small, draw::Align::Left, LIGHT,
                    draw::Weight::SemiBold);
    drawPips(canvas, {LIGHT_AREA.x + 200, LIGHT_AREA.y + 5, 184, 12},
             rules::MAX_LIGHT, light, LIGHT);
    drawBands(canvas, light);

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
    drawButton(canvas, scene, LOG_BUTTON, "Fight Log", true);
}

void drawHero(draw::Canvas& canvas, const Scene& scene)
{
    const Shown& shown = scene.shown;
    const draw::Point offset = heroOffset(scene);
    const draw::Box area = moved(HERO_AREA, offset.x, offset.y);
    canvas.fillBox(area, PANEL);
    canvas.outlineBox(area, offset.x != 0 ? DAMAGE : PANEL_EDGE,
                      offset.x != 0 ? 3 : 1);
    canvas.drawText("You", moved(HERO_NAME, offset.x, 0),
                    draw::TextSize::Medium, draw::Align::Left, TEXT,
                    draw::Weight::SemiBold);

    // Health as a bar, with its numbers on it
    const draw::Box bar = moved(HERO_HEALTH, offset.x, 0);
    canvas.fillBox(bar, HEALTH_LOST);
    const int most = shown.maxHealth > 0 ? shown.maxHealth : 1;
    const int left = shown.health > 0 ? shown.health : 0;
    canvas.fillBox({bar.x, bar.y, bar.width * left / most, bar.height},
                   HEALTH);
    canvas.drawText(std::to_string(left) + " / " +
                        std::to_string(shown.maxHealth) + " health",
                    bar, draw::TextSize::Tiny, draw::Align::Center, TEXT,
                    draw::Weight::SemiBold);

    // Guard and Stamina, side by side
    const draw::Box guard = moved(HERO_GUARD, offset.x, 0);
    drawGuardIcon(canvas, {guard.x, guard.y + 2, 26, 26});
    canvas.drawText("Guard " + std::to_string(shown.guard),
                    {guard.x + 30, guard.y, guard.width - 30, guard.height},
                    draw::TextSize::Small, draw::Align::Left,
                    shown.guard > 0 ? GUARD : DIM, draw::Weight::SemiBold);
    const draw::Box stamina = moved(HERO_STAMINA, offset.x, 0);
    canvas.drawText("Stamina " + std::to_string(shown.stamina),
                    {stamina.x + 30, stamina.y, 120, stamina.height},
                    draw::TextSize::Small, draw::Align::Left,
                    shown.stamina > 0 ? STAMINA : DIM,
                    draw::Weight::SemiBold);
    drawPips(canvas, {stamina.x + 152, stamina.y + 9, 72, 12},
             rules::STAMINA_PER_TURN, shown.stamina, STAMINA);

    for (const Chip& chip :
         statusChips(shown.statuses, HERO_STATUSES, HERO_WIDTH))
    {
        drawStatusChip(canvas, moved(chip.box, offset.x, 0), chip.status,
                       shown.statuses[chip.status]);
    }

    // The finds, and then the Gear in play, with a find that wakes glowing
    canvas.drawText("Finds", {HERO_NAME.x, HERO_LIST_TOP, HERO_WIDTH, 20},
                    draw::TextSize::Tiny, draw::Align::Left, BRASS,
                    draw::Weight::SemiBold);
    const std::vector<Tip> rows = listTips(scene);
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
            drawListRow(canvas, moved(row.box, offset.x, 0),
                        (def != nullptr ? def->name : find.id) +
                            (find.broken ? " (broken)" : ""),
                        find.broken, glow);
        }
        else
        {
            const rules::CardDef* def =
                scene.catalog.findCard(shown.inPlay[place].id);
            drawListRow(canvas, moved(row.box, offset.x, 0),
                        def != nullptr ? def->name : shown.inPlay[place].id,
                        false, 0);
        }
    }
    int gearTop = HERO_LIST_TOP + HERO_ROW *
                                      static_cast<int>(
                                          shown.finds.size() + 1);
    if (shown.finds.empty())
    {
        canvas.drawText("none", {HERO_NAME.x, HERO_LIST_TOP + HERO_ROW,
                                 HERO_WIDTH, HERO_ROW},
                        draw::TextSize::Small, draw::Align::Left, DIM,
                        draw::Weight::Light);
        gearTop += HERO_ROW;
    }
    gearTop += 6;
    if (gearTop + HERO_ROW <= HERO_LIST_BOTTOM)
    {
        canvas.drawText(shown.inPlay.empty() ? "Gear in play: none"
                                             : "Gear in play",
                        {HERO_NAME.x, gearTop, HERO_WIDTH, 20},
                        draw::TextSize::Tiny, draw::Align::Left, BRASS,
                        draw::Weight::SemiBold);
    }
}

std::vector<Tip> heroTips(const Scene& scene)
{
    std::vector<Tip> tips = listTips(scene);
    for (const Chip& chip :
         statusChips(scene.shown.statuses, HERO_STATUSES, HERO_WIDTH))
    {
        tips.push_back({Tip::Kind::Status, rules::HERO, chip.status,
                        chip.box, chip.box});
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

void drawPiles(draw::Canvas& canvas, const Scene& scene)
{
    drawPile(canvas, DRAW_PILE, "Draw", scene.shown.drawPile.size());
    drawPile(canvas, DISCARD_PILE, "Discard",
             scene.shown.discardPile.size());
    canvas.fillBox(USED_UP_PILE, PANEL);
    canvas.outlineBox(USED_UP_PILE, BRASS_DULL, 1);
    canvas.drawText("Used up " +
                        std::to_string(scene.shown.usedUpPile.size()),
                    USED_UP_PILE, draw::TextSize::Tiny, draw::Align::Center,
                    TEXT, draw::Weight::SemiBold);
}

void drawButtons(draw::Canvas& canvas, const Scene& scene)
{
    if (scene.shown.over)
    {
        drawButton(canvas, scene, END_TURN_BUTTON, scene.leave, true);
    }
    else
    {
        drawButton(canvas, scene, END_TURN_BUTTON, "End Turn",
                   scene.canEndTurn);
    }
    drawButton(canvas, scene, UNDO_BUTTON, "Undo", scene.canUndo);
    if (!scene.canUndo && !scene.undoReason.empty())
    {
        canvas.drawText(scene.undoReason, UNDO_REASON, draw::TextSize::Small,
                        draw::Align::Right, DIM, draw::Weight::Light);
    }
}

}
