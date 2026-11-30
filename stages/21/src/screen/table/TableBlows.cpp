// From Chapter 21: the caver on the card table, and the blows that cross
// it, from the one who strikes to what's struck, as TableDraw.h says
#include <algorithm>   // std::max, for a blow's trail
#include <string>      // std::string, for the caver's picture's name
#include "screen/Palette.h"
#include "screen/Pictures.h"
#include "TableDraw.h"

namespace screen::table
{

namespace
{

// How far along a blow's crossing its trail starts behind it, in
// thousandths of the way across
constexpr int TRAIL = 260;

// How far down the caver's box, and an enemy's figure, a blow leaves from
// and lands, in thousandths of its height: about the chest
constexpr int CHEST = 420;

// The thousandths along a crossing at this many thousandths of its time,
// fast at first and slowing as it lands
int eased(int p)
{
    return 1000 - (1000 - p) * (1000 - p) / 1000;
}

// The point this many thousandths of the way from one point to another
draw::Point along(draw::Point from, draw::Point to, int thousandths)
{
    return {from.x + (to.x - from.x) * thousandths / 1000,
            from.y + (to.y - from.y) * thousandths / 1000};
}

// The chest of whoever is in this box, where a blow leaves and lands
draw::Point chestOf(const draw::Box& box)
{
    return {box.x + box.width / 2, box.y + box.height * CHEST / 1000};
}

// The box of the figure of the caver, HERO, or the enemy at this place, at
// this time, or a box with no width if it isn't on the table
draw::Box figureOf(const Scene& scene, int who)
{
    if (who == rules::HERO)
    {
        return caverNow(scene);
    }
    if (who < 0 || static_cast<std::size_t>(who) >=
                       scene.shown.enemies.size())
    {
        return {};
    }
    const auto place = static_cast<std::size_t>(who);
    if (enemyBox(scene.shown, place, scene.now).width <= 0)
    {
        return {};
    }
    return enemyFigureNow(scene, place);
}

}

bool isBlow(const rules::Event& event)
{
    return event.kind == rules::EventKind::Damaged && event.by != event.who;
}

int blowProgress(const Beat& beat, Ms now)
{
    const Ms leaves = beat.start - BLOW;
    if (!isBlow(beat.event) || now < leaves || now >= beat.start)
    {
        return -1;
    }
    return static_cast<int>((now - leaves) * 1000 / BLOW);
}

int blowLean(const Beat& beat, Ms now)
{
    const int crossing = blowProgress(beat, now);
    if (crossing >= 0)
    {
        return crossing;
    }
    const Ms since = now - beat.start;
    if (!isBlow(beat.event) || since < 0 || since >= BLOW)
    {
        return 0;
    }
    return static_cast<int>(1000 - since * 1000 / BLOW);
}

draw::Box caverNow(const Scene& scene)
{
    const draw::Point shake = heroOffset(scene);
    int lunge = 0;
    for (const Beat& beat : scene.beats)
    {
        if (isBlow(beat.event) && beat.event.by == rules::HERO)
        {
            lunge = std::max(lunge, blowLean(beat, scene.now));
        }
    }
    return moved(CAVER_BOX, shake.x + BLOW_LUNGE * lunge / 1000, shake.y);
}

void drawCaver(draw::Canvas& canvas, const Scene& scene)
{
    canvas.drawPicture(std::string(CAVER_PICTURE), caverNow(scene));
}

void drawBlows(draw::Canvas& canvas, const Scene& scene)
{
    for (const Beat& beat : scene.beats)
    {
        const int p = blowProgress(beat, scene.now);
        if (p < 0)
        {
            continue;
        }
        const draw::Box from = figureOf(scene, beat.event.by);
        const draw::Box to = figureOf(scene, beat.event.who);
        if (from.width <= 0 || to.width <= 0)
        {
            continue;
        }

        // A streak: a wide glow, a narrower one, and a bright core, from
        // its trail to its head, which reaches what it strikes as it lands
        const draw::Point start = chestOf(from);
        const draw::Point end = chestOf(to);
        const int head = eased(p);
        const draw::Point front = along(start, end, head);
        const draw::Point back = along(start, end, std::max(0, head - TRAIL));
        const draw::Color color =
            beat.event.by == rules::HERO ? LIGHT : DAMAGE;
        canvas.drawLine(back, front, faded(color, 300), 14);
        canvas.drawLine(back, front, faded(color, 650), 7);
        canvas.drawLine(along(start, end, std::max(0, head - TRAIL / 2)),
                        front, TEXT, 3);
        canvas.fillBox({front.x - 6, front.y - 6, 12, 12}, color);
    }
}

}
