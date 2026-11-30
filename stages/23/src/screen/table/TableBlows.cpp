// From Chapter 21: the caver on the card table, and the blows that cross
// it, from the one who strikes to what's struck, as TableDraw.h says
#include <algorithm>   // std::max, for how far the caver leans
#include <string>      // std::string, for the caver's picture's name
#include "Blows.h"
#include "screen/Palette.h"
#include "screen/Pictures.h"
#include "TableDraw.h"

namespace screen::table
{

namespace
{

// How far down the caver's box, and an enemy's figure, a blow leaves from
// and lands, in thousandths of its height: about the chest
constexpr int CHEST = 420;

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

// From playtest 4: the kind of blow an event is, from the card, the move or
// the find that struck it, as Blows.h says: the caver's by the card's id,
// and an enemy's by its own id and its move's
BlowKind blowKindOf(const Scene& scene, const rules::Event& event)
{
    if (event.by == rules::HERO || event.by < 0 ||
        static_cast<std::size_t>(event.by) >= scene.shown.enemies.size())
    {
        return cardBlow(event.id);
    }
    return moveBlow(
        scene.shown.enemies[static_cast<std::size_t>(event.by)].id,
        event.id);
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
        // From playtest 4, each blow is drawn as the kind it is as it
        // crosses, and leaves its mark for IMPACT once it lands
        const int p = blowProgress(beat, scene.now);
        const Ms since = scene.now - beat.start;
        const bool marking = isBlow(beat.event) && since >= 0 &&
                             since < IMPACT;
        if (p < 0 && !marking)
        {
            continue;
        }
        const draw::Box from = figureOf(scene, beat.event.by);
        const draw::Box to = figureOf(scene, beat.event.who);
        if (from.width <= 0 || to.width <= 0)
        {
            continue;
        }
        const BlowPath path = {
            chestOf(from), chestOf(to),
            beat.event.by == rules::HERO ? LIGHT : DAMAGE};
        const BlowKind kind = blowKindOf(scene, beat.event);
        if (p >= 0)
        {
            drawBlowShape(canvas, kind, path, p);
        }
        else
        {
            drawBlowMark(canvas, kind, path,
                         static_cast<int>(since * 1000 / IMPACT));
        }
    }
}

}
