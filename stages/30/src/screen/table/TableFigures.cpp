// From playtest 7: how the card table moves and draws the enemies'
// figures, which the lamp lights: a hit's shake, an arrival's drop, the
// rise of a move made where it stands, a blow's lunge and a fall, as
// TableDraw.h says, and from the look survey's Job 2, each at its own size,
// those further back drawn first.
#include "TableDraw.h"
#include "TableLamp.h"
#include "screen/Pictures.h"

namespace screen::table
{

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
            // From Chapter 30, at the pace its beat plays at
            if (const Ms shake = atPace(SHAKE, beat.pace);
                since < shake && beat.event.amount + beat.event.blocked > 0)
            {
                const int left = static_cast<int>(shake - since);
                const int side = (since * 100 / beat.pace / 45) % 2 == 0
                                     ? 1
                                     : -1;
                offset.x +=
                    side * SHAKE_DISTANCE * left / static_cast<int>(shake);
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
        // From playtest 7, it rises where it stands as it moves, and only
        // lunges toward the caver as its blow crosses the table, so a move
        // that isn't a blow never looks like one
        const int p = progressOf(beat, scene.now);
        if (p >= 0 && beat.event.kind == rules::EventKind::EnemyMoved &&
            beat.event.who == at)
        {
            lunge.y -= RISE * (p < 500 ? p : 1000 - p) * 2 / 1000;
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
    // From the look survey's Job 2, at its own size, where it stands in the
    // row, as the layout says
    const ShownEnemy& enemy = scene.shown.enemies[place];
    draw::Box figure = enemyPartsNow(scene, place).square;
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
    // From the look survey's Job 2, those standing further back first, so
    // those in front are drawn over them
    for (const bool back : {true, false})
    {
        for (const std::size_t place : onTable(scene.shown, scene.now))
        {
            if (enemyPartsNow(scene, place).back != back)
            {
                continue;
            }
            const draw::Box figure = enemyFigureNow(scene, place);
            if (figure.height > 0)
            {
                canvas.drawPicture(
                    enemyPicture(scene.shown.enemies[place].id), figure,
                    figureTint(lightAt(scene)));
            }
        }
    }
}

}
