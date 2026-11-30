// From playtest 4: how each kind of blow is drawn as it crosses the table,
// and the mark it leaves where it lands, with the canvas's lines and boxes,
// as Blows.h says, from the look survey's Job 5 with the sparks it strikes.
#include <algorithm>   // std::clamp, std::max and std::min, for progress
#include <cmath>       // std::cos, std::sin and std::lround, for arcs
#include <cstdlib>     // std::abs, for how far a rock is thrown
#include <vector>      // std::vector, for the points along a curve
#include "Blows.h"
#include "TableAmbience.h"
#include "screen/Palette.h"

namespace screen::table
{

namespace
{

// The colors a blow's things are drawn in: a pick's or a knife's steel, a
// hammer's iron head and its haft's wood, a rock's stone, and teeth
constexpr draw::Color STEEL = {226, 230, 236};
constexpr draw::Color IRON = {116, 112, 108};
constexpr draw::Color WOOD = {150, 108, 66};
constexpr draw::Color STONE = {164, 150, 128};
constexpr draw::Color BONE = {240, 230, 206};

// A half turn, for angles in radians
constexpr float HALF_TURN = 3.14159265f;

// An angle in degrees, in radians
float degrees(float angle)
{
    return angle * HALF_TURN / 180.0f;
}

// The thousandths along at this many thousandths of the time, fast at
// first and slowing as it ends
int easeOut(int p)
{
    return 1000 - (1000 - p) * (1000 - p) / 1000;
}

// The thousandths along at this many thousandths of the time, slow at first
// and fastest as it ends, as a falling hammer is
int easeIn(int p)
{
    return p * p / 1000;
}

// The point at x and y, to the nearest unit
draw::Point at(float x, float y)
{
    return {static_cast<int>(std::lround(x)),
            static_cast<int>(std::lround(y))};
}

// The point this many thousandths of the way from one point to another
draw::Point along(draw::Point from, draw::Point to, int thousandths)
{
    return {from.x + (to.x - from.x) * thousandths / 1000,
            from.y + (to.y - from.y) * thousandths / 1000};
}

// Which way the blow goes across the table: 1 to the right, -1 to the left
int sideOf(const BlowPath& path)
{
    return path.to.x >= path.from.x ? 1 : -1;
}

// The point this far from the middle, at this angle in degrees, measured
// from straight ahead, the way the blow goes, and down
draw::Point around(draw::Point middle, float radius, float angle, int side)
{
    return at(static_cast<float>(middle.x) +
                  static_cast<float>(side) * radius *
                      std::cos(degrees(angle)),
              static_cast<float>(middle.y) +
                  radius * std::sin(degrees(angle)));
}

// Draws a line that glows: a wide faint glow in the color, a narrower and
// stronger one, and a bright core, at this many thousandths of its strength
void glowLine(draw::Canvas& canvas, draw::Point from, draw::Point to,
              draw::Color color, int width, int strength)
{
    canvas.drawLine(from, to, faded(color, strength * 3 / 10), width * 2);
    canvas.drawLine(from, to, faded(color, strength * 7 / 10), width);
    canvas.drawLine(from, to, faded(TEXT, strength * 9 / 10),
                    std::max(1, width / 3));
}

// Draws the points as a trail that glows more toward its end, its head
void drawTrail(draw::Canvas& canvas, const std::vector<draw::Point>& points,
               draw::Color color, int width, int strength)
{
    const int count = static_cast<int>(points.size());
    for (int at = 1; at < count; ++at)
    {
        const int share = at * 1000 / (count - 1);
        glowLine(canvas, points[static_cast<std::size_t>(at - 1)],
                 points[static_cast<std::size_t>(at)], color,
                 std::max(2, width * share / 1000), strength * share / 1000);
    }
}

// Draws a burst of rays round a point, from this far out to that far, at
// this many thousandths of its strength
void drawRays(draw::Canvas& canvas, draw::Point middle, int rays,
              float inner, float outer, draw::Color color, int width,
              int strength)
{
    for (int ray = 0; ray < rays; ++ray)
    {
        const float angle = 360.0f * static_cast<float>(ray) /
                                static_cast<float>(rays) +
                            15.0f;
        glowLine(canvas, around(middle, inner, angle, 1),
                 around(middle, outer, angle, 1), color, width, strength);
    }
}

// Draws a ring round a point, flattened down to this many thousandths of
// its width, as dust thrown out along the floor is
void drawRing(draw::Canvas& canvas, draw::Point middle, float radius,
              int flat, draw::Color color, int width, int strength)
{
    constexpr int SIDES = 16;
    draw::Point last = middle;
    for (int side = 0; side <= SIDES; ++side)
    {
        const float angle = degrees(360.0f * static_cast<float>(side) /
                                    static_cast<float>(SIDES));
        const draw::Point point =
            at(static_cast<float>(middle.x) + radius * std::cos(angle),
               static_cast<float>(middle.y) +
                   radius * std::sin(angle) * static_cast<float>(flat) /
                       1000.0f);
        if (side > 0)
        {
            canvas.drawLine(last, point, faded(color, strength), width);
        }
        last = point;
    }
}

// A pick swung overhead: its arc sweeps from behind what it strikes, over
// it and down through it, with the pick's head on its haft at the arc's end
void drawSwing(draw::Canvas& canvas, const BlowPath& path, int p)
{
    const int side = sideOf(path);
    const draw::Point middle = {path.to.x - 30 * side, path.to.y - 4};
    const float radius = 74.0f;
    const float head =
        -160.0f + 195.0f * static_cast<float>(easeOut(p)) / 1000.0f;
    std::vector<draw::Point> arc;
    for (int step = 0; step <= 10; ++step)
    {
        const float angle =
            std::max(-160.0f, head - 100.0f + 10.0f * static_cast<float>(
                                                          step));
        arc.push_back(around(middle, radius, angle, side));
    }
    const int strength = std::min(1000, p * 4);
    drawTrail(canvas, arc, path.color, 12, strength);
    const draw::Point blade = around(middle, radius, head, side);
    canvas.drawLine(middle, blade, faded(WOOD, strength), 4);
    canvas.drawLine(around(blade, 18.0f, head + 90.0f, side),
                    around(blade, 14.0f, head - 90.0f, side),
                    faded(STEEL, strength), 6);
}

// A hammer brought down on what it strikes: its haft swings down from
// straight up beside it, faster as it falls, with its head blurred behind
// it, low enough that it never reaches up to the panels
void drawHammer(draw::Canvas& canvas, const BlowPath& path, int p)
{
    const int side = sideOf(path);
    const draw::Point pivot = {path.to.x - 84 * side, path.to.y + 6};
    const float length = 92.0f;
    const float angle =
        -100.0f + 94.0f * static_cast<float>(easeIn(p)) / 1000.0f;
    const int strength = std::min(1000, p * 4);
    for (int ghost = 2; ghost >= 0; --ghost)
    {
        const float back = angle - 16.0f * static_cast<float>(ghost);
        const int shade = ghost == 0 ? strength : strength / (ghost * 4);
        const draw::Point head = around(pivot, length, back, side);
        if (ghost == 0)
        {
            canvas.drawLine(pivot, head, faded(WOOD, shade), 5);
        }
        const draw::Point top = around(head, 22.0f, back - 90.0f, side);
        const draw::Point foot = around(head, 22.0f, back + 90.0f, side);
        canvas.drawLine(top, foot, faded(path.color, shade * 2 / 5), 26);
        canvas.drawLine(top, foot, faded(IRON, shade), 18);
    }
}

// A rock thrown in an arc, tumbling, with the dust of its path behind it
void drawThrown(draw::Canvas& canvas, const BlowPath& path, int p)
{
    const int side = sideOf(path);
    const draw::Point from = {path.from.x + 30 * side, path.from.y - 24};
    const int height = 70 + std::abs(path.to.x - from.x) / 5;
    const auto place = [&](int q)
    {
        const draw::Point straight = along(from, path.to, q);
        return draw::Point{straight.x,
                           straight.y -
                               4 * height * q / 1000 * (1000 - q) / 1000};
    };
    for (int dust = 1; dust <= 6; ++dust)
    {
        const int q = p - dust * 45;
        if (q > 0)
        {
            const draw::Point puff = place(q);
            const int size = 7 - dust;
            canvas.fillBox({puff.x - size / 2, puff.y - size / 2, size, size},
                           faded(STONE, 600 - dust * 90));
        }
    }
    const draw::Point rock = place(p);
    const float turn = 720.0f * static_cast<float>(p) / 1000.0f;
    for (int face = 0; face < 6; ++face)
    {
        const float angle = turn + 60.0f * static_cast<float>(face % 3);
        const bool edge = face < 3;
        canvas.drawLine(around(rock, edge ? 12.0f : 10.0f, angle, 1),
                        around(rock, edge ? 12.0f : 10.0f, angle + 180.0f, 1),
                        edge ? IRON : STONE, edge ? 20 : 16);
    }
    canvas.fillBox({rock.x - 5, rock.y - 7, 5, 5}, BONE);
}

// A blade thrust straight in: a glint where it starts, then a fast thrust
// whose point reaches what it strikes as it lands
void drawStab(draw::Canvas& canvas, const BlowPath& path, int p)
{
    const int side = sideOf(path);
    if (p < 400)
    {
        const int glint = p < 200 ? p * 5 : (400 - p) * 5;
        const draw::Point start = {path.from.x + 28 * side, path.from.y};
        glowLine(canvas, {start.x - 10, start.y}, {start.x + 10, start.y},
                 path.color, 3, glint);
        glowLine(canvas, {start.x, start.y - 10}, {start.x, start.y + 10},
                 path.color, 3, glint);
        return;
    }
    const int q = easeOut((p - 400) * 1000 / 600);
    const draw::Point point = {path.to.x - (150 - 158 * q / 1000) * side,
                               path.to.y};
    const draw::Point hilt = {point.x - 72 * side, point.y};
    glowLine(canvas, hilt, point, path.color, 6, 1000);
    canvas.drawLine(hilt, point, STEEL, 3);
    canvas.drawLine(point, around(point, 14.0f, 155.0f, side), STEEL, 3);
    canvas.drawLine(point, around(point, 14.0f, -155.0f, side), STEEL, 3);
}

// A charge's spark, or a gas's puff, on a low arc, sputtering as it goes,
// that bursts as it lands, as its mark shows
void drawBlast(draw::Canvas& canvas, const BlowPath& path, int p)
{
    const draw::Point spark = along(path.from, path.to, easeOut(p));
    const int lift = 40 * p / 1000 * (1000 - p) / 1000 * 4;
    const draw::Point at = {spark.x, spark.y - lift};
    const int flicker = (p / 60) % 2 == 0 ? 1000 : 600;
    drawRays(canvas, at, 6, 3.0f, 12.0f, path.color, 3, flicker);
    canvas.fillBox({at.x - 4, at.y - 4, 8, 8}, faded(BONE, flicker));
}

// Jaws that open wide over what they strike and close on it, their teeth
// meeting as the blow lands, at this many thousandths of their strength
void drawBite(draw::Canvas& canvas, const BlowPath& path, int p,
              int fade = 1000)
{
    constexpr int WIDTH = 96;
    constexpr int TEETH = 6;
    const int gap = 74 - 68 * easeIn(p) / 1000;
    const int strength = std::min(1000, p * 3) * fade / 1000;
    for (const int jaw : {-1, 1})
    {
        std::vector<draw::Point> line;
        std::vector<draw::Point> teeth;
        for (int step = 0; step <= TEETH * 2; ++step)
        {
            const int across = step * 1000 / (TEETH * 2);
            const int middle = 2 * across - 1000;
            const int arch = 16 * (1000 - middle * middle / 1000) / 1000;
            const int x = path.to.x - WIDTH / 2 + WIDTH * across / 1000;
            const int y = path.to.y + jaw * (gap / 2 + arch);
            line.push_back({x, y});
            teeth.push_back({x, step % 2 == 1 ? y - jaw * 15 : y});
        }
        drawTrail(canvas, line, path.color, 7, strength);
        for (std::size_t tooth = 1; tooth < teeth.size(); ++tooth)
        {
            canvas.drawLine(teeth[tooth - 1], teeth[tooth],
                            faded(BONE, strength), 3);
        }
    }
}

// Three claws that rake across what they strike, one after another, at
// this many thousandths of their strength
void drawClaw(draw::Canvas& canvas, const BlowPath& path, int p,
              int fade = 1000)
{
    const int side = sideOf(path);
    for (int claw = 0; claw < 3; ++claw)
    {
        const int q = std::clamp((p - claw * 110) * 1000 / 680, 0, 1000);
        if (q <= 0)
        {
            continue;
        }
        const draw::Point start = {path.to.x + (40 - claw * 6) * side,
                                   path.to.y - 58 + claw * 22};
        const draw::Point end = {path.to.x - (46 + claw * 6) * side,
                                 path.to.y + 26 + claw * 22};
        glowLine(canvas, start, along(start, end, easeOut(q)), path.color, 8,
                 fade);
    }
}

// The point on a dive down from one point and up into another, this many
// thousandths of the way along it
draw::Point diveAt(const BlowPath& path, int t)
{
    const draw::Point low = {(path.from.x + path.to.x) / 2,
                             std::max(path.from.y, path.to.y) + 150};
    const int u = 1000 - t;
    return {(u * u / 1000 * path.from.x + 2 * u * t / 1000 * low.x +
             t * t / 1000 * path.to.x) /
                1000,
            (u * u / 1000 * path.from.y + 2 * u * t / 1000 * low.y +
             t * t / 1000 * path.to.y) /
                1000};
}

// A wing's swoop: a dive down toward the floor and up into what it
// strikes, its wings swept back at the trail's head
void drawSwoop(draw::Canvas& canvas, const BlowPath& path, int p)
{
    const int head = easeOut(p);
    std::vector<draw::Point> trail;
    for (int step = 0; step <= 12; ++step)
    {
        trail.push_back(diveAt(path, std::max(0, head - 380 + step * 380 /
                                                                  12)));
    }
    drawTrail(canvas, trail, path.color, 10, 1000);
    const draw::Point tip = trail.back();
    const draw::Point back = trail[trail.size() - 3];
    const int dx = tip.x - back.x;
    const int dy = tip.y - back.y;
    for (const int wing : {-1, 1})
    {
        const draw::Point end = {tip.x - dx * 2 - wing * dy * 2,
                                 tip.y - dy * 2 + wing * dx * 2};
        glowLine(canvas, tip, along(tip, end, 600), path.color, 6, 1000);
    }
}

// A lash: a tail or a whip that uncoils toward what it strikes, its wave
// running out to its tip, which cracks as it lands
void drawLash(draw::Canvas& canvas, const BlowPath& path, int p)
{
    const int reach = easeOut(p);
    const draw::Point tip = along(path.from, path.to, reach);
    const float dx = static_cast<float>(tip.x - path.from.x);
    const float dy = static_cast<float>(tip.y - path.from.y);
    const float length = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
    std::vector<draw::Point> line;
    for (int step = 0; step <= 16; ++step)
    {
        const float s = static_cast<float>(step) / 16.0f;
        const float wave =
            18.0f * s * (1.0f - s) * 4.0f *
            std::sin(s * 3.0f * HALF_TURN -
                     static_cast<float>(p) * 0.012f);
        line.push_back(at(static_cast<float>(path.from.x) + dx * s -
                              dy / length * wave,
                          static_cast<float>(path.from.y) + dy * s +
                              dx / length * wave));
    }
    drawTrail(canvas, line, path.color, 6, 1000);
}

// A cry: rings that cross the table, one after another, growing as they go
void drawCry(draw::Canvas& canvas, const BlowPath& path, int p)
{
    const int side = sideOf(path);
    for (int ring = 0; ring < 3; ++ring)
    {
        const int q = p - ring * 180;
        if (q < 0 || q > 1000)
        {
            continue;
        }
        const draw::Point middle = along(path.from, path.to, q);
        const float radius = 14.0f + static_cast<float>(q) / 30.0f;
        const int strength = q < 800 ? 1000 : (1000 - q) * 5;
        for (int step = 1; step <= 8; ++step)
        {
            const float angle = -50.0f + 12.5f * static_cast<float>(step);
            glowLine(canvas, around(middle, radius, angle - 12.5f, side),
                     around(middle, radius, angle, side), path.color, 5,
                     strength);
        }
    }
}

}

void drawBlowShape(draw::Canvas& canvas, BlowKind kind,
                   const BlowPath& path, int crossing)
{
    const int p = std::clamp(crossing, 0, 1000);
    switch (kind)
    {
    case BlowKind::Swing: drawSwing(canvas, path, p); return;
    case BlowKind::Hammer: drawHammer(canvas, path, p); return;
    case BlowKind::Thrown: drawThrown(canvas, path, p); return;
    case BlowKind::Stab: drawStab(canvas, path, p); return;
    case BlowKind::Blast: drawBlast(canvas, path, p); return;
    case BlowKind::Bite: drawBite(canvas, path, p); return;
    case BlowKind::Claw: drawClaw(canvas, path, p); return;
    case BlowKind::Swoop: drawSwoop(canvas, path, p); return;
    case BlowKind::Lash: drawLash(canvas, path, p); return;
    case BlowKind::Cry: drawCry(canvas, path, p); return;
    }
}

void drawBlowMark(draw::Canvas& canvas, BlowKind kind, const BlowPath& path,
                  int after)
{
    const int p = std::clamp(after, 0, 1000);
    const int fade = 1000 - p;
    const draw::Point hit = path.to;
    const float out = static_cast<float>(p);
    drawSparks(canvas, kind, path, p);   // from the look survey's Job 5
    switch (kind)
    {
    case BlowKind::Swing:
    case BlowKind::Lash:
        drawRays(canvas, hit, 6, 10.0f + out / 40.0f, 22.0f + out / 18.0f,
                 path.color, 4, fade);
        return;
    case BlowKind::Hammer:
        drawRing(canvas, {hit.x, hit.y + 30}, 14.0f + out / 16.0f, 450,
                 path.color, 5, fade);
        drawRays(canvas, hit, 8, 16.0f + out / 30.0f, 30.0f + out / 14.0f,
                 STONE, 4, fade);
        return;
    case BlowKind::Thrown:
        for (int chip = 0; chip < 6; ++chip)
        {
            const draw::Point flung =
                around(hit, 6.0f + out / 22.0f, 60.0f * chip - 75.0f, 1);
            const int fall = p * p / 25000;
            canvas.fillBox({flung.x - 3, flung.y - 3 + fall, 6, 6},
                           faded(STONE, fade));
        }
        return;
    case BlowKind::Stab:
        glowLine(canvas, {hit.x - 26 * fade / 1000, hit.y},
                 {hit.x + 26 * fade / 1000, hit.y}, path.color, 4, fade);
        glowLine(canvas, {hit.x, hit.y - 26 * fade / 1000},
                 {hit.x, hit.y + 26 * fade / 1000}, path.color, 4, fade);
        return;
    case BlowKind::Blast:
        drawRing(canvas, hit, 12.0f + out / 9.0f, 1000, path.color, 6, fade);
        drawRays(canvas, hit, 12, 10.0f + out / 14.0f, 34.0f + out / 8.0f,
                 path.color, 5, fade);
        return;
    case BlowKind::Bite:
        drawBite(canvas, path, 1000, fade);
        for (int drop = 0; drop < 3; ++drop)
        {
            const int x = hit.x - 24 + drop * 24;
            const int y = hit.y + 14 + p * (40 + drop * 10) / 1000;
            canvas.fillBox({x - 2, y, 4, 8}, faded(DAMAGE, fade));
        }
        return;
    case BlowKind::Claw:
    case BlowKind::Swoop:
        drawClaw(canvas, path, 1000, fade);
        return;
    case BlowKind::Cry:
        drawRing(canvas, hit, 20.0f + out / 12.0f, 1000, path.color, 4,
                 fade);
        return;
    }
}

}
