// From Chapter 21: the caver on the card table, and the blows that cross
// it, from the one who strikes to what's struck, as TableDraw.h says
#include <algorithm>   // std::max, for how far the caver leans
#include <optional>    // std::optional, for where a blow lands
#include <string>      // std::string, for the caver's picture's name
#include "Blows.h"
#include "screen/Palette.h"
#include "screen/Pictures.h"
#include "TableDraw.h"
#include "TableLamp.h"

namespace screen::table
{

namespace
{

// How far down the caver's box a blow leaves from and lands, in
// thousandths of its height: about the chest
constexpr int CHEST = 420;

// Where a blow leaves from and lands on the caver, HERO, or the enemy at
// this place, at this time: the caver's chest, and from the look survey's
// seams, the middle of what's painted of a creature, as its grit is thrown
// from, so a flat one's lands on its body, not by its name; or nowhere if
// it isn't on the table
std::optional<draw::Point> strikeAt(const Scene& scene, int who)
{
    if (who == rules::HERO)
    {
        const draw::Box caver = caverNow(scene);
        return draw::Point{caver.x + caver.width / 2,
                           caver.y + caver.height * CHEST / 1000};
    }
    if (who < 0 || static_cast<std::size_t>(who) >=
                       scene.shown.enemies.size())
    {
        return std::nullopt;
    }
    const auto place = static_cast<std::size_t>(who);
    if (enemyBox(scene.shown, place, scene.now).width <= 0)
    {
        return std::nullopt;
    }

    // The painted part's middle, as far down its square as it is at rest,
    // in the square as it's drawn now, lunging, dropping in or falling
    const EnemyParts parts = enemyPartsNow(scene, place);
    const draw::Box now = enemyFigureNow(scene, place);
    if (now.height <= 0 || parts.square.height <= 0)
    {
        return std::nullopt;
    }
    const int down = parts.figure.y - parts.square.y +
                     parts.figure.height / 2;
    return draw::Point{now.x + now.width / 2,
                       now.y + now.height * down / parts.square.height};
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
    // From Chapter 30, at the pace its beat plays at
    const Ms blow = atPace(BLOW, beat.pace);
    const Ms leaves = beat.start - blow;
    if (!isBlow(beat.event) || now < leaves || now >= beat.start)
    {
        return -1;
    }
    return static_cast<int>((now - leaves) * 1000 / blow);
}

int blowLean(const Beat& beat, Ms now)
{
    const int crossing = blowProgress(beat, now);
    if (crossing >= 0)
    {
        return crossing;
    }
    const Ms since = now - beat.start;
    const Ms blow = atPace(BLOW, beat.pace);
    if (!isBlow(beat.event) || since < 0 || since >= blow)
    {
        return 0;
    }
    return static_cast<int>(1000 - since * 1000 / blow);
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
    canvas.drawPicture(std::string(CAVER_PICTURE), caverNow(scene),
                       figureTint(lightAt(scene)));
}

void drawBlows(draw::Canvas& canvas, const Scene& scene)
{
    for (const Beat& beat : scene.beats)
    {
        // From playtest 4, each blow is drawn as the kind it is as it
        // crosses, and leaves its mark for IMPACT once it lands
        const int p = blowProgress(beat, scene.now);
        const Ms since = scene.now - beat.start;
        const Ms impact = atPace(IMPACT, beat.pace);
        const bool marking = isBlow(beat.event) && since >= 0 &&
                             since < impact;
        if (p < 0 && !marking)
        {
            continue;
        }
        const std::optional<draw::Point> from =
            strikeAt(scene, beat.event.by);
        const std::optional<draw::Point> to = strikeAt(scene, beat.event.who);
        if (!from.has_value() || !to.has_value())
        {
            continue;
        }
        const bool byCaver = beat.event.by == rules::HERO;
        const BlowPath path = {*from, *to, byCaver ? LIGHT : DAMAGE,
                               byCaver};
        const BlowKind kind = blowKindOf(scene, beat.event);
        if (p >= 0)
        {
            drawBlowShape(canvas, kind, path, p);
        }
        else
        {
            drawBlowMark(canvas, kind, path,
                         static_cast<int>(since * 1000 / impact));
        }
    }
}

}
