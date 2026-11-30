#include "art.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <string>

namespace {

constexpr float pi = 3.14159265f;

// How far apart the floor's height samples are.
constexpr float floorStep = 40.0f;

// How far apart the side walls' depth samples are.
constexpr float wallStep = 30.0f;

// How many plates make up the Crawler's body.
constexpr int plateCount = 8;

// One plate of the Crawler's body.
struct Plate {
    float x;
    float y;
    float rx;
    float ry;
};

// The colors that mark out each kind of card.
struct CardLook {
    Color frameTop;
    Color frameBottom;
    Color artTop;
    Color artBottom;
};

// Returns a random float between lo and hi.
float roll(std::mt19937& rng, float lo, float hi)
{
    return std::uniform_real_distribution<float>(lo, hi)(rng);
}

// Clamps t to the range 0 to 1 and eases it in and out.
float smooth01(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Returns the point a share t of the way from a to b.
SDL_FPoint lerp(SDL_FPoint a, SDL_FPoint b, float t)
{
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

// Returns a point on the curve that starts at a, bends toward b and ends
// at d.
SDL_FPoint bezier(SDL_FPoint a, SDL_FPoint b, SDL_FPoint d, float t)
{
    return lerp(lerp(a, b, t), lerp(b, d, t), t);
}

// Draws the part of a curve between shares from and to as a thick line.
void curve(Canvas& c, SDL_FPoint a, SDL_FPoint b, SDL_FPoint d, float width,
           Color color, float from = 0.0f, float to = 1.0f)
{
    constexpr int steps = 16;
    SDL_FPoint points[steps + 1];
    for (int i = 0; i <= steps; ++i) {
        points[i] = bezier(a, b, d, from + (to - from) * i / steps);
    }
    c.polyline(points, steps + 1, width, color);
}

// Draws part of an ellipse's outline between two angles in radians.
void ellipseArc(Canvas& c, float cx, float cy, float rx, float ry,
                float from, float to, float width, Color color)
{
    constexpr int steps = 20;
    SDL_FPoint points[steps + 1];
    for (int i = 0; i <= steps; ++i) {
        const float a = from + (to - from) * i / steps;
        points[i] = {cx + rx * std::cos(a), cy + ry * std::sin(a)};
    }
    c.polyline(points, steps + 1, width, color);
}

// Works out where each plate of the Crawler's body sits for a pose.
void placePlates(const CrawlerPose& p, Plate (&plates)[plateCount])
{
    for (int i = 0; i < plateCount; ++i) {
        const float t = static_cast<float>(i) / (plateCount - 1);
        const float arch = 48.0f + 38.0f * std::sin(pi * (0.15f + 0.85f * t));
        const float breathe = std::sin(p.time * 2.3f - i * 0.75f) * 2.2f;
        float x = (-140.0f + 290.0f * t) * (1.0f - 0.12f * p.hunker);
        x -= p.lunge * 170.0f * (1.0f - 0.75f * t);
        x += p.flinch * 14.0f * (1.0f - 0.5f * t);
        float y = -arch + breathe;
        y += p.hunker * 16.0f * (0.5f + 0.5f * std::sin(pi * t));
        y += p.lunge * 10.0f * (1.0f - t);
        y += p.death * (arch - 22.0f) * (0.8f + 0.2f * t);
        const float r = 34.0f - 10.0f * t;
        plates[i] = {p.x + x, p.y + y, r * (1.02f + 0.1f * p.hunker),
                     r * 0.94f};
    }
}

// Works out where the Crawler's head sits, in front of its first plate.
Plate placeHead(const Plate& first)
{
    return {first.x - first.rx * 0.92f, first.y + first.ry * 0.32f, 21.0f,
            17.0f};
}

// Draws one jointed leg from a hip, up to a knee and down to the ground;
// spread says how far forward (negative) or back the leg reaches, and
// curl folds it up under the body.
void drawLeg(Canvas& c, SDL_FPoint hip, float ground, float spread,
             float phase, float curl, float width, Color color)
{
    const float lift = std::max(0.0f, std::sin(phase)) * 5.0f;
    const float step = std::cos(phase) * 6.0f;
    SDL_FPoint foot{hip.x + spread * 1.3f + step, ground - lift};
    SDL_FPoint knee{hip.x + spread * 0.9f + step * 0.5f,
                    hip.y - 7.0f - lift * 0.4f};
    foot = lerp(foot, {hip.x + spread * 0.3f, hip.y + 6.0f}, curl);
    knee = lerp(knee, {hip.x + spread * 0.5f, hip.y - 4.0f}, curl);
    const SDL_FPoint points[3] = {hip, knee, foot};
    c.polyline(points, 3, width, color);
}

// Draws the caver's pick held at the hand with its handle along the angle;
// swing runs from 0 at rest to 1 mid-strike, when the iron catches the
// light.
void drawPick(Canvas& c, SDL_FPoint hand, float angle, float swing,
              Color body)
{
    const SDL_FPoint dir{std::cos(angle), std::sin(angle)};
    const SDL_FPoint side{-dir.y, dir.x};
    const SDL_FPoint end{hand.x + dir.x * 62.0f, hand.y + dir.y * 62.0f};
    c.line(hand.x - dir.x * 14.0f, hand.y - dir.y * 14.0f, end.x, end.y, 5.0f,
           mix(body, rgb(70, 50, 34), 0.4f + 0.6f * swing));
    const SDL_FPoint pickTip{end.x + side.x * 26.0f - dir.x * 9.0f,
                             end.y + side.y * 26.0f - dir.y * 9.0f};
    const SDL_FPoint adzeTip{end.x - side.x * 20.0f - dir.x * 6.0f,
                             end.y - side.y * 20.0f - dir.y * 6.0f};
    const SDL_FPoint bend{end.x + dir.x * 7.0f, end.y + dir.y * 7.0f};
    curve(c, pickTip, bend, adzeTip, 6.0f,
          mix(rgb(34, 34, 40), rgb(120, 122, 132), swing));
    if (swing > 0.3f) {
        curve(c, pickTip, bend, adzeTip, 1.5f,
              rgb(230, 214, 190, 0.6f * swing), 0.1f, 0.45f);
    }
}

// How far forward (negative) or back a plate's legs reach: the front legs
// reach forward, the back legs back, and none stand straight down.
float legSpread(int plate)
{
    const float t = static_cast<float>(plate) / (plateCount - 1);
    const float spread = -28.0f + 50.0f * t;
    if (std::fabs(spread) < 14.0f) {
        return plate % 2 == 0 ? -14.0f : 14.0f;
    }
    return spread;
}

// Fills one teardrop of flame standing on (x, y).
void flameShape(Canvas& c, float x, float y, float size, float sway,
                float stretch, Color color)
{
    const float r = size * 0.42f;
    const SDL_FPoint tip{x + sway * size, y - size * 1.3f * stretch};
    const SDL_FPoint left{x - r, y - r};
    const SDL_FPoint right{x + r, y - r};
    SDL_FPoint points[24];
    int n = 0;
    for (int i = 0; i <= 10; ++i) {
        const float a = pi * i / 10.0f;
        points[n++] = {x + r * std::cos(a), y - r + r * std::sin(a)};
    }
    const SDL_FPoint leftBend{x - r, y - r - size * 0.55f};
    const SDL_FPoint rightBend{x + r, y - r - size * 0.55f};
    for (int i = 1; i <= 6; ++i) {
        points[n++] = bezier(left, leftBend, tip, i / 6.0f);
    }
    for (int i = 1; i < 6; ++i) {
        points[n++] = bezier(tip, rightBend, right, i / 6.0f);
    }
    c.polygon(points, n, color);
}

// Returns the colors for a kind of card: red for attacks, blue for Guard,
// amber for Light, and the deep violet of the dark for Blind Swing.
const CardLook& lookFor(CardKind kind)
{
    static const CardLook looks[] = {
        {rgb(164, 70, 50), rgb(96, 34, 28), rgb(74, 34, 28), rgb(26, 13, 13)},
        {rgb(74, 108, 150), rgb(36, 54, 88), rgb(32, 46, 70),
         rgb(11, 17, 28)},
        {rgb(196, 148, 58), rgb(118, 80, 30), rgb(74, 50, 22),
         rgb(24, 16, 9)},
        {rgb(150, 74, 46), rgb(84, 36, 22), rgb(68, 34, 24), rgb(24, 12, 9)},
        {rgb(62, 120, 132), rgb(28, 60, 70), rgb(26, 50, 56),
         rgb(9, 19, 22)},
        {rgb(204, 140, 44), rgb(124, 74, 20), rgb(76, 48, 18),
         rgb(26, 15, 6)},
        {rgb(96, 72, 156), rgb(42, 30, 80), rgb(30, 22, 52),
         rgb(6, 4, 12)},
    };
    return looks[static_cast<int>(kind)];
}

// Draws a pick swinging, the picture for Pick Swing and Blind Swing.
void drawPickArt(Canvas& c, float dim)
{
    // Swish marks behind the pick, then the handle and the iron head.
    c.arc(-8.0f, 22.0f, 48.0f, -2.75f, -1.25f, 3.0f,
          rgb(255, 230, 200, 0.16f * dim));
    c.arc(-8.0f, 22.0f, 39.0f, -2.6f, -1.4f, 2.0f,
          rgb(255, 230, 200, 0.1f * dim));
    c.line(-30.0f, 30.0f, 22.0f, -22.0f, 9.0f, rgb(22, 15, 10));
    c.line(-30.0f, 30.0f, 22.0f, -22.0f, 5.5f, shade(rgb(158, 106, 64), dim));
    c.line(-23.0f, 20.0f, 12.0f, -15.0f, 1.4f, shade(rgb(220, 176, 124), dim));
    const SDL_FPoint tipA{-5.0f, -38.0f};
    const SDL_FPoint bend{33.0f, -28.5f};
    const SDL_FPoint tipB{35.0f, -1.0f};
    curve(c, tipA, bend, tipB, 10.0f, rgb(20, 20, 24));
    curve(c, tipA, bend, tipB, 6.5f, shade(rgb(174, 180, 192), dim));
    curve(c, tipA, bend, tipB, 1.6f, shade(rgb(250, 250, 255), dim), 0.1f,
          0.55f);
}

// Draws a sledgehammer, the picture for Heavy Hammer.
void drawHammerArt(Canvas& c, float dim)
{
    c.arc(-6.0f, 26.0f, 50.0f, -2.8f, -1.2f, 3.0f,
          rgb(255, 230, 200, 0.16f * dim));
    c.line(-32.0f, 34.0f, 14.0f, -12.0f, 10.0f, rgb(22, 15, 10));
    c.line(-32.0f, 34.0f, 14.0f, -12.0f, 6.5f, shade(rgb(150, 98, 58), dim));
    // The head is a heavy block set square across the end of the handle.
    c.push();
    c.translate(18.0f, -16.0f);
    c.rotate(0.785f);
    c.roundRect(-30.0f, -14.0f, 60.0f, 28.0f, 5.0f, rgb(16, 16, 20),
                rgb(16, 16, 20));
    c.roundRect(-27.0f, -11.0f, 54.0f, 22.0f, 4.0f,
                shade(rgb(150, 154, 166), dim), shade(rgb(70, 72, 82), dim));
    c.line(-22.0f, -6.0f, 22.0f, -6.0f, 1.6f,
           shade(rgb(235, 235, 245, 0.8f), dim));
    c.pop();
}

// Draws a coil of rope with a clip on its end, the picture for Rope Line.
void drawRopeArt(Canvas& c, float dim)
{
    const Color dark = rgb(30, 20, 12);
    const Color rope = shade(rgb(204, 166, 108), dim);
    for (int ring = 0; ring < 4; ++ring) {
        const float rx = 30.0f - ring * 3.5f;
        const float ry = 20.0f - ring * 2.5f;
        const float y = -6.0f + ring * 2.0f;
        ellipseArc(c, 0.0f, y, rx, ry, 0.0f, 2.0f * pi, 7.0f, dark);
        ellipseArc(c, 0.0f, y, rx, ry, 0.0f, 2.0f * pi, 4.5f, rope);
    }
    curve(c, {24.0f, 6.0f}, {38.0f, 18.0f}, {26.0f, 32.0f}, 7.0f, dark);
    curve(c, {24.0f, 6.0f}, {38.0f, 18.0f}, {26.0f, 32.0f}, 4.5f, rope);
    c.roundRect(14.0f, 28.0f, 16.0f, 12.0f, 5.0f,
                shade(rgb(190, 196, 210), dim), shade(rgb(90, 96, 110), dim));
    c.roundRect(18.0f, 31.0f, 8.0f, 6.0f, 3.0f, rgb(20, 24, 30),
                rgb(20, 24, 30));
}

// Draws a corked flask of lamp oil, the picture for Lamp Oil.
void drawOilArt(Canvas& c, float dim, float time)
{
    c.roundRect(-19.0f, -9.0f, 38.0f, 44.0f, 9.0f, rgb(20, 16, 12),
                rgb(20, 16, 12));
    c.roundRect(-16.0f, -6.0f, 32.0f, 38.0f, 7.0f,
                shade(rgb(110, 92, 70, 0.9f), dim),
                shade(rgb(50, 40, 30, 0.9f), dim));
    const float slosh = std::sin(time * 2.0f) * 1.5f;
    c.roundRect(-13.0f, 8.0f + slosh, 26.0f, 21.0f - slosh, 5.0f,
                shade(rgb(255, 196, 80), dim), shade(rgb(196, 110, 24), dim));
    c.roundRect(-8.0f, -22.0f, 16.0f, 16.0f, 3.0f, rgb(20, 16, 12),
                rgb(20, 16, 12));
    c.roundRect(-5.5f, -20.0f, 11.0f, 14.0f, 2.0f,
                shade(rgb(110, 92, 70), dim), shade(rgb(70, 58, 44), dim));
    c.roundRect(-8.0f, -31.0f, 16.0f, 10.0f, 3.0f, shade(rgb(140, 96, 60), dim),
                shade(rgb(90, 58, 34), dim));
    c.line(-10.0f, -1.0f, -10.0f, 22.0f, 2.0f,
           shade(rgb(255, 255, 255, 0.35f), dim));
}

// Draws a closed eye, which Blind Swing shows above its pick.
void drawClosedEye(Canvas& c, float x, float y, float dim)
{
    const Color lid = shade(rgb(214, 200, 240), dim);
    curve(c, {x - 16.0f, y}, {x, y + 10.0f}, {x + 16.0f, y}, 2.6f, lid);
    for (const float along : {-0.6f, -0.2f, 0.2f, 0.6f}) {
        const float lx = x + along * 14.0f;
        const float ly = y + 5.0f * (1.0f - along * along);
        c.line(lx, ly, lx + along * 4.0f, ly + 6.0f, 1.8f, lid);
    }
}

// Draws the picture on a card, centered on the canvas origin.
void drawCardArt(Canvas& c, CardKind kind, float dim, float time)
{
    switch (kind) {
    case CardKind::PickSwing:
        drawPickArt(c, dim);
        break;
    case CardKind::HeavyHammer:
        drawHammerArt(c, dim);
        break;
    case CardKind::RopeLine:
        drawRopeArt(c, dim);
        break;
    case CardKind::LampOil:
        drawOilArt(c, dim, time);
        break;
    case CardKind::BlindSwing:
        // The pick, barely seen, under a closed eye.
        drawPickArt(c, dim * 0.55f);
        drawClosedEye(c, -14.0f, -24.0f, dim);
        break;
    case CardKind::Brace:
        drawShield(c, 0.0f, 0.0f, 64.0f, shade(rgb(164, 194, 226), dim),
                   shade(rgb(60, 86, 126), dim));
        break;
    case CardKind::TrimTheWick:
        // A candle stub with a tall, living flame.
        c.roundRect(-13.0f, 8.0f, 26.0f, 30.0f, 4.0f,
                    shade(rgb(240, 228, 200), dim),
                    shade(rgb(150, 130, 104), dim));
        c.line(0.0f, 9.0f, 0.0f, 1.0f, 2.2f, rgb(30, 22, 18));
        drawFlame(c, 0.0f, 3.0f, 24.0f, time);
        break;
    }
}

} // namespace

Cave makeCave(unsigned seed)
{
    std::mt19937 rng(seed);
    Cave cave;
    for (float x = roll(rng, 0.0f, 30.0f); x < 1300.0f;
         x += roll(rng, 44.0f, 104.0f)) {
        // The roof over the Crawler stays high so its next move is clear.
        const bool overCrawler = x > 700.0f && x < 1120.0f;
        const float longest = overCrawler ? 80.0f : 170.0f;
        cave.stalactites.push_back({x, roll(rng, 24.0f, 66.0f),
                                    roll(rng, 28.0f, longest),
                                    roll(rng, -9.0f, 9.0f)});
    }
    for (int i = 0; i < 6; ++i) {
        const float x = i < 3 ? roll(rng, 16.0f, 170.0f)
                              : roll(rng, 1110.0f, 1264.0f);
        cave.stalagmites.push_back({x, roll(rng, 20.0f, 46.0f),
                                    roll(rng, 22.0f, 70.0f),
                                    roll(rng, -6.0f, 6.0f)});
    }
    for (int i = 0; i < 30; ++i) {
        cave.patches.push_back(
            {roll(rng, 0.0f, 1280.0f), roll(rng, 20.0f, 440.0f),
             roll(rng, 50.0f, 150.0f), roll(rng, 30.0f, 90.0f),
             roll(rng, -1.0f, 1.0f)});
    }
    for (float x = 0.0f; x <= 1280.0f + floorStep; x += floorStep) {
        cave.floor.push_back(groundY + roll(rng, -5.0f, 5.0f));
    }
    for (float y = 0.0f; y <= 520.0f; y += wallStep) {
        const float overhang = 70.0f * std::max(0.0f, 1.0f - y / 300.0f);
        cave.leftWall.push_back(overhang + roll(rng, 8.0f, 46.0f));
        cave.rightWall.push_back(overhang + roll(rng, 8.0f, 46.0f));
    }
    for (int i = 0; i < 12; ++i) {
        cave.stones.push_back(
            {roll(rng, 0.0f, 1280.0f), roll(rng, groundY + 4.0f, groundY + 22),
             roll(rng, 5.0f, 18.0f), roll(rng, 3.0f, 6.0f)});
    }
    return cave;
}

void drawCaveWall(Canvas& c, const Cave& cave)
{
    c.rect(0.0f, 0.0f, 1280.0f, 720.0f, rgb(9, 10, 15), rgb(28, 25, 28));
    for (const WallPatch& p : cave.patches) {
        const Color tone = p.tone > 0.0f ? rgb(72, 64, 62, 0.16f * p.tone)
                                         : rgb(0, 0, 0, -0.3f * p.tone);
        c.glow(p.x, p.y, p.rx, p.ry, tone);
    }
}

void drawCaveRocks(Canvas& c, const Cave& cave, SDL_FPoint lamp,
                   float light)
{
    const Color rock = rgb(15, 14, 18);
    std::vector<SDL_FPoint> edge;

    // The side walls, each filled as a fan from a point far off screen.
    const float wallBottom =
        static_cast<float>(cave.leftWall.size() - 1) * wallStep;
    edge.push_back({-4.0f, -4.0f});
    for (size_t i = 0; i < cave.leftWall.size(); ++i) {
        edge.push_back({cave.leftWall[i], static_cast<float>(i) * wallStep});
    }
    edge.push_back({-4.0f, wallBottom});
    c.fan({-900.0f, 260.0f}, edge.data(), static_cast<int>(edge.size()),
          rock);
    edge.clear();
    edge.push_back({1284.0f, -4.0f});
    for (size_t i = 0; i < cave.rightWall.size(); ++i) {
        edge.push_back({1280.0f - cave.rightWall[i],
                        static_cast<float>(i) * wallStep});
    }
    edge.push_back({1284.0f, wallBottom});
    c.fan({2180.0f, 260.0f}, edge.data(), static_cast<int>(edge.size()),
          rock);

    // Stalactites, the side facing the lamp catching some of its light.
    for (const Spike& s : cave.stalactites) {
        const SDL_FPoint tip{s.x + s.lean, s.length};
        const SDL_FPoint shape[3] = {
            {s.x - s.width * 0.5f, -4.0f}, {s.x + s.width * 0.5f, -4.0f}, tip};
        c.polygon(shape, 3, rock);
        const float side = lamp.x < s.x ? -1.0f : 1.0f;
        const float distance = std::hypot(tip.x - lamp.x, tip.y - lamp.y);
        const float lit =
            std::clamp(1.0f - distance / 900.0f, 0.0f, 1.0f) * light;
        const SDL_FPoint sliver[3] = {{s.x + side * s.width * 0.5f, -4.0f},
                                      {s.x + side * s.width * 0.2f, -4.0f},
                                      tip};
        c.polygon(sliver, 3, rgb(130, 98, 70, 0.15f * lit),
                  rgb(140, 106, 76, 0.6f * lit));
        c.circle(tip.x, tip.y - 1.5f, 1.7f,
                 rgb(180, 190, 200, 0.25f + 0.5f * lit));
    }

    // The floor, filled as a fan from far below the screen, with a rim.
    edge.clear();
    edge.push_back({-40.0f, 760.0f});
    for (size_t i = 0; i < cave.floor.size(); ++i) {
        edge.push_back({static_cast<float>(i) * floorStep, cave.floor[i]});
    }
    edge.push_back({1320.0f, 760.0f});
    c.fan({640.0f, 2600.0f}, edge.data(), static_cast<int>(edge.size()),
          rgb(26, 23, 26));
    c.polyline(edge.data() + 1, static_cast<int>(edge.size()) - 2, 2.0f,
               rgb(92, 76, 66, 0.45f));

    // Stalagmites by the walls, and stones on the floor.
    for (const Spike& s : cave.stalagmites) {
        const SDL_FPoint shape[3] = {{s.x - s.width * 0.5f, groundY + 8.0f},
                                     {s.x + s.width * 0.5f, groundY + 8.0f},
                                     {s.x + s.lean, groundY - s.length}};
        c.polygon(shape, 3, rgb(24, 22, 26), rock);
    }
    for (const Stone& s : cave.stones) {
        c.ellipse(s.x, s.y, s.rx, s.ry, rgb(50, 44, 45), rgb(20, 18, 21));
    }
}

SDL_FPoint lampSpot(const CaverPose& pose)
{
    const float bob = std::sin(pose.time * 2.1f) * 1.4f;
    return {pose.x + 22.0f, pose.y - 158.0f + bob};
}

void drawCaver(Canvas& c, const CaverPose& p)
{
    const float bob = std::sin(p.time * 2.1f) * 1.4f;
    const Color body = mix(rgb(15, 14, 19), rgb(170, 36, 30), p.hurt * 0.75f);

    // The front arm swings the pick from behind the shoulder, over the
    // head and out in front; it only catches the lamplight out front.
    const float s = std::clamp(p.swing, 0.0f, 1.0f);
    const SDL_FPoint shoulder{14.0f, -132.0f + bob};
    const float armAngle = 1.25f - 1.4f * s;
    const SDL_FPoint hand{shoulder.x + 34.0f * std::cos(armAngle),
                          shoulder.y + 34.0f * std::sin(armAngle)};
    const float shaftAngle = -2.5f + 3.05f * s;
    const bool pickInFront = s > 0.35f;

    c.push();
    c.translate(p.x, p.y);
    if (!pickInFront) {
        drawPick(c, hand, shaftAngle, s, body);
    }

    // The back arm, the pack and the legs.
    c.line(-12.0f, -128.0f + bob, -20.0f, -92.0f + bob, 11.0f, body);
    c.roundRect(-40.0f, -140.0f + bob, 24.0f, 54.0f, 8.0f, body, body);
    c.line(-9.0f, -82.0f, -15.0f, -10.0f, 15.0f, body);
    c.line(9.0f, -82.0f, 15.0f, -10.0f, 15.0f, body);
    c.ellipse(-17.0f, -6.0f, 14.0f, 7.0f, body, body);
    c.ellipse(19.0f, -6.0f, 14.0f, 7.0f, body, body);

    // The body, the head and the helmet with its lamp.
    c.roundRect(-23.0f, -144.0f + bob, 46.0f, 70.0f, 15.0f, body, body);
    c.circle(4.0f, -150.0f + bob, 12.0f, body);
    SDL_FPoint dome[13];
    for (int i = 0; i <= 12; ++i) {
        const float a = pi + pi * i / 12.0f;
        dome[i] = {4.0f + 16.0f * std::cos(a),
                   -153.0f + bob + 14.0f * std::sin(a)};
    }
    c.polygon(dome, 13, body);
    c.line(-14.0f, -153.0f + bob, 24.0f, -153.0f + bob, 4.0f, body);
    c.roundRect(15.0f, -163.0f + bob, 8.0f, 9.0f, 2.0f, rgb(76, 64, 48),
                rgb(36, 31, 26));
    c.arc(4.0f, -153.0f + bob, 15.0f, -2.7f, -0.7f, 1.6f,
          rgb(140, 104, 72, 0.6f));

    if (pickInFront) {
        drawPick(c, hand, shaftAngle, s, body);
    }
    c.line(shoulder.x, shoulder.y, hand.x, hand.y, 11.0f, body);
    c.circle(hand.x, hand.y, 6.0f, body);
    c.pop();
}

void drawCrawler(Canvas& c, const CrawlerPose& p)
{
    Plate plates[plateCount];
    placePlates(p, plates);
    const Plate head = placeHead(plates[0]);
    const float seen =
        std::clamp(p.light, 0.25f, 1.0f) * (1.0f - 0.55f * p.death);
    const Color white = rgb(255, 255, 255);
    const Color shell = mix(shade(rgb(232, 226, 212), seen), white, p.flash);
    const Color belly =
        mix(shade(rgb(126, 114, 114), seen), white, p.flash * 0.6f);
    const Color rim = shade(rgb(40, 33, 37), seen);
    const Color under = shade(rgb(70, 60, 62), seen);
    const Color nearLeg =
        mix(shade(rgb(206, 196, 186), seen), white, p.flash * 0.5f);
    const Color farLeg = shade(rgb(104, 94, 94), seen);
    const float tuck = 1.0f - 0.45f * p.hunker;

    // Far legs, behind the body, stepping out of time with the near ones.
    for (int i = 0; i < plateCount; ++i) {
        const Plate& q = plates[i];
        drawLeg(c, {q.x + q.rx * 0.25f, q.y + q.ry * 0.55f}, p.y - 5.0f,
                legSpread(i) * tuck - 6.0f, p.time * 5.0f + i * 0.9f + pi,
                p.death, 3.2f, farLeg);
    }
    // A dark underside joins the plates into one long body.
    SDL_FPoint spine[plateCount + 1];
    spine[0] = {head.x, head.y + 4.0f};
    for (int i = 0; i < plateCount; ++i) {
        spine[i + 1] = {plates[i].x, plates[i].y + plates[i].ry * 0.35f};
    }
    c.polyline(spine, plateCount + 1, 34.0f, under);

    // Plates from tail to head, so each one overlaps the one behind it,
    // with a ridge, a sheen and two short spines on each.
    for (int i = plateCount - 1; i >= 0; --i) {
        const Plate& q = plates[i];
        c.ellipse(q.x, q.y, q.rx + 2.5f, q.ry + 2.5f, rim, rim);
        c.ellipse(q.x, q.y, q.rx, q.ry, shell, belly);
        ellipseArc(c, q.x, q.y, q.rx * 0.74f, q.ry * 0.8f, -1.1f, 1.1f, 2.0f,
                   fade(rim, 0.55f));
        c.glow(q.x - q.rx * 0.2f, q.y - q.ry * 0.45f, q.rx * 0.55f,
               q.ry * 0.3f, rgb(255, 250, 240, 0.4f * seen));
        for (const float along : {-0.25f, 0.2f}) {
            const float x = q.x + q.rx * along;
            const float y = q.y - q.ry * (0.97f - along * along);
            c.line(x, y, x + 5.0f, y - 8.0f - q.rx * 0.08f, 2.2f, rim);
        }
    }
    // Near legs, in front of the body.
    for (int i = 0; i < plateCount; ++i) {
        const Plate& q = plates[i];
        drawLeg(c, {q.x - q.rx * 0.1f, q.y + q.ry * 0.65f}, p.y,
                legSpread(i) * tuck, p.time * 5.0f + i * 0.9f, p.death, 4.0f,
                nearLeg);
    }

    // The head: a smaller plate with pits where eyes would be, hooked
    // mandibles and long feelers.
    c.ellipse(head.x, head.y, head.rx + 2.5f, head.ry + 2.5f, rim, rim);
    c.ellipse(head.x, head.y, head.rx, head.ry, shell, belly);
    for (int k = 0; k < 3; ++k) {
        c.circle(head.x - head.rx * (0.45f - 0.2f * k),
                 head.y - head.ry * (0.15f + 0.18f * k), 2.1f,
                 fade(rim, 0.85f));
    }
    const Color jaw =
        mix(shade(rgb(150, 104, 88), seen), white, p.flash * 0.5f);
    const Color jawTip = shade(rgb(64, 30, 26), seen);
    const SDL_FPoint base{head.x - head.rx * 0.7f, head.y + head.ry * 0.45f};
    const float open = p.jaw * 14.0f;
    for (const float side : {-1.0f, 1.0f}) {
        const SDL_FPoint root{base.x + 2.0f, base.y + 4.0f * side};
        const SDL_FPoint bend{base.x - 20.0f, base.y + (15.0f + open) * side};
        const SDL_FPoint tip{base.x - 31.0f,
                             base.y + (open * 0.7f + 1.0f) * side};
        curve(c, root, bend, tip, 6.5f, jaw, 0.0f, 0.45f);
        curve(c, root, bend, tip, 4.5f, jaw, 0.4f, 0.8f);
        curve(c, root, bend, tip, 2.6f, jawTip, 0.75f, 1.0f);
    }
    const SDL_FPoint root{head.x - head.rx * 0.2f, head.y - head.ry * 0.8f};
    const float sway =
        std::sin(p.time * 1.3f) * 10.0f + std::sin(p.time * 3.1f) * 3.0f;
    const float pull = p.flinch * 30.0f;
    const Color feeler = shade(rgb(214, 204, 192), seen);
    curve(c, {root.x + 6.0f, root.y + 2.0f},
          {root.x - 26.0f + sway * 0.4f + pull, root.y - 64.0f},
          {root.x - 96.0f + sway + pull * 1.5f, root.y - 52.0f + sway * 0.4f},
          1.8f, shade(feeler, 0.6f));
    curve(c, root, {root.x - 42.0f + sway * 0.5f + pull, root.y - 74.0f},
          {root.x - 118.0f + sway + pull * 1.5f, root.y - 38.0f + sway * 0.6f},
          2.2f, feeler);

    // Lamplight catches the edges facing the caver; Guard shows as a cold
    // shimmer along the plates.
    c.setAdditive(true);
    const float warm = 0.4f * std::min(p.light, 1.0f) * (1.0f - p.death);
    ellipseArc(c, head.x, head.y, head.rx - 1.0f, head.ry - 1.0f, 2.2f, 4.2f,
               2.5f, rgb(255, 190, 120, warm));
    for (int i = 0; i < plateCount; ++i) {
        const Plate& q = plates[i];
        const float t = static_cast<float>(i) / (plateCount - 1);
        ellipseArc(c, q.x, q.y, q.rx - 1.0f, q.ry - 1.0f, 3.3f, 4.4f, 2.5f,
                   rgb(255, 190, 120, warm * (1.0f - 0.7f * t)));
    }
    if (p.guard > 0.01f) {
        const float pulse = 0.75f + 0.25f * std::sin(p.time * 4.0f);
        for (const Plate& q : plates) {
            ellipseArc(c, q.x, q.y, q.rx + 4.0f, q.ry + 4.0f, -2.7f, -0.4f,
                       3.0f, rgb(120, 180, 255, 0.55f * p.guard * pulse));
        }
    }
    c.setAdditive(false);
}

SDL_FPoint crawlerHead(const CrawlerPose& pose)
{
    Plate plates[plateCount];
    placePlates(pose, plates);
    const Plate head = placeHead(plates[0]);
    return {head.x - head.rx * 0.7f - 26.0f, head.y + head.ry * 0.45f};
}

void drawBat(Canvas& c, const BatPose& p)
{
    const float seen =
        std::clamp(p.light, 0.25f, 1.0f) * (1.0f - 0.5f * p.death);
    const Color white = rgb(255, 255, 255);
    const Color fur = mix(shade(rgb(84, 70, 74), seen), white, p.flash * 0.8f);
    const Color furDark =
        mix(shade(rgb(40, 32, 36), seen), white, p.flash * 0.6f);
    const Color skin = mix(shade(rgb(66, 52, 58), seen), white, p.flash * 0.6f);
    const Color bone = shade(rgb(128, 110, 112), seen);
    // The wings beat fast, faster in anger, and fold up when it dies.
    const float beat = std::sin(p.time * (11.0f + 6.0f * p.anger)) *
                       (1.0f - p.death);
    c.push();
    c.translate(p.x, p.y);
    c.rotate(p.tilt + p.death * 2.4f);

    for (const float side : {-1.0f, 1.0f}) {
        const float lift = beat * 20.0f;
        const float span = 64.0f * (1.0f - 0.65f * p.death);
        const SDL_FPoint shoulder{side * 5.0f, -6.0f};
        const SDL_FPoint wrist{side * span * 0.45f, -15.0f - lift * 0.6f};
        const SDL_FPoint fingers[4] = {
            {side * span, -6.0f - lift},
            {side * span * 0.8f, 10.0f - lift * 0.7f},
            {side * span * 0.55f, 18.0f - lift * 0.45f},
            {side * span * 0.28f, 15.0f - lift * 0.2f}};
        // The trailing edge dips in between the finger bones.
        SDL_FPoint edge[12];
        int n = 0;
        edge[n++] = shoulder;
        edge[n++] = wrist;
        for (int f = 0; f < 4; ++f) {
            edge[n++] = fingers[f];
            const SDL_FPoint next = f < 3 ? fingers[f + 1]
                                          : SDL_FPoint{side * 4.0f, 10.0f};
            const SDL_FPoint middle = lerp(fingers[f], next, 0.5f);
            edge[n++] = lerp(middle, wrist, 0.22f);
        }
        edge[n++] = {side * 4.0f, 10.0f};
        c.fan(shoulder, edge, n, skin);
        for (const SDL_FPoint& tip : fingers) {
            c.line(wrist.x, wrist.y, tip.x, tip.y, 1.5f, bone);
        }
        c.line(shoulder.x, shoulder.y, wrist.x, wrist.y, 2.5f, bone);
    }

    // The body and head, with pointed ears and a wet sheen.
    c.ellipse(0.0f, 4.0f, 12.0f, 16.0f, fur, furDark);
    c.circle(0.0f, -13.0f, 10.0f, fur);
    for (const float side : {-1.0f, 1.0f}) {
        const SDL_FPoint ear[3] = {{side * 3.0f, -20.0f},
                                   {side * 9.5f, -15.0f},
                                   {side * 8.0f, -31.0f}};
        c.polygon(ear, 3, fur);
        c.line(side * 4.0f, 20.0f, side * 6.0f, 26.0f, 2.0f, furDark);
    }
    c.arc(-2.0f, 2.0f, 10.0f, -2.4f, -1.2f, 1.6f,
          rgb(220, 230, 245, 0.45f * seen));
    if (p.fangs) {
        for (const float side : {-1.0f, 1.0f}) {
            const SDL_FPoint fang[3] = {{side * 1.0f, -7.0f},
                                        {side * 4.5f, -7.0f},
                                        {side * 2.5f, -2.0f}};
            c.polygon(fang, 3, shade(white, std::max(seen, 0.6f)));
        }
    }

    // The eyes catch whatever light there is: amber, or red once angry.
    if (p.death < 0.5f) {
        const Color eye = mix(rgb(255, 206, 120), rgb(255, 56, 40), p.anger);
        c.setAdditive(true);
        for (const float side : {-1.0f, 1.0f}) {
            c.glow(side * 4.0f, -14.0f, 7.0f, 7.0f,
                   fade(eye, 0.35f + 0.4f * p.anger));
            c.circle(side * 4.0f, -14.0f, 1.9f, eye);
        }
        c.setAdditive(false);
    }
    c.pop();
}

SDL_FPoint unlitFace(const UnlitPose& p)
{
    const float sink = p.death * 60.0f;
    return {p.x - 72.0f + p.flinch * 14.0f, p.y - 214.0f + sink};
}

void drawUnlit(Canvas& c, const UnlitPose& p)
{
    const float fadeOut = 1.0f - p.death;
    const float sink = p.death * 60.0f;
    const float x = p.x + p.flinch * 14.0f;
    const float y = p.y + sink;
    const float breathe = std::sin(p.time * 1.4f) * 3.0f;
    // As it dies, it fades into the dark it came from.
    const Color pale = rgb(200, 200, 214);
    const float lit = 0.5f + 0.5f * p.light;
    const Color body =
        fade(mix(shade(rgb(26, 24, 34), lit), pale, p.flash * 0.5f), fadeOut);
    const Color deep =
        fade(mix(rgb(12, 11, 16), pale, p.flash * 0.3f), fadeOut);
    const Color limb = mix(shade(rgb(34, 30, 42), lit), pale, p.flash * 0.5f);
    const Color hollow = rgb(0, 0, 0, fadeOut);

    // A ring of darkness around it, as if it drinks the light.
    c.glow(x - 30.0f, y - 150.0f, 280.0f, 240.0f,
           rgb(0, 0, 0, 0.6f * fadeOut));

    // The far arm rests on the floor behind it.
    const SDL_FPoint farArm[3] = {{x + 50.0f, y - 170.0f + breathe},
                                  {x + 118.0f, y - 112.0f},
                                  {x + 126.0f, y - 6.0f}};
    c.polyline(farArm, 3, 10.0f, fade(limb, fadeOut));
    for (int f = 0; f < 4; ++f) {
        const float spread = (static_cast<float>(f) - 1.5f) * 9.0f;
        c.line(x + 126.0f, y - 6.0f, x + 134.0f + spread, y + 2.0f, 2.5f,
               fade(limb, fadeOut));
    }

    // The hunched body, its ragged hem trailing on the floor, and the hood.
    c.ellipse(x, y - 90.0f + breathe * 0.5f, 106.0f, 96.0f, body, deep);
    c.ellipse(x - 12.0f, y - 160.0f + breathe, 86.0f, 80.0f, body, deep);
    for (int i = 0; i < 9; ++i) {
        const float hx = x - 92.0f + static_cast<float>(i) * 23.0f;
        const float sway = std::sin(p.time * 2.0f + static_cast<float>(i)) * 3;
        const SDL_FPoint rag[3] = {{hx - 12.0f, y - 20.0f},
                                   {hx + 12.0f, y - 20.0f},
                                   {hx + sway, y + 2.0f}};
        c.polygon(rag, 3, deep);
    }
    c.ellipse(x - 60.0f, y - 214.0f + breathe, 52.0f, 60.0f, body, deep);
    c.ellipse(x - 72.0f, y - 210.0f + breathe, 30.0f, 39.0f, hollow, hollow);

    // Smoke rises from its head and shoulders like hair.
    for (int i = 0; i < 6; ++i) {
        const auto k = static_cast<float>(i);
        const SDL_FPoint root{x - 100.0f + k * 26.0f,
                              y - 236.0f + std::fabs(k - 2.0f) * 14.0f};
        const float sway = std::sin(p.time * 1.6f + k * 1.3f) * 16.0f;
        const float rise = 70.0f + 30.0f * std::sin(k * 2.1f) + 60.0f * p.death;
        const SDL_FPoint smoke[3] = {
            root,
            {root.x + sway * 0.5f, root.y - rise * 0.5f},
            {root.x + sway, root.y - rise}};
        c.polyline(smoke, 3, 7.0f, rgb(0, 0, 0, 0.55f * fadeOut));
        c.line(smoke[1].x, smoke[1].y, smoke[2].x, smoke[2].y, 3.0f,
               rgb(0, 0, 0, 0.4f * fadeOut));
    }

    // The near arm: it rests on the floor, or stretches across the cave to
    // grasp the caver or to close over the lamp.
    const float out = std::max(p.reach, p.clench);
    const SDL_FPoint shoulder{x - 70.0f, y - 165.0f + breathe};
    const SDL_FPoint rest{x - 172.0f, y - 6.0f};
    const SDL_FPoint hand = lerp(rest, p.grab, smooth01(out));
    const SDL_FPoint elbow{(shoulder.x + hand.x) * 0.5f,
                           std::min(shoulder.y, hand.y) - 40.0f * (1.0f - out)};
    const SDL_FPoint arm[3] = {shoulder, elbow, hand};
    c.polyline(arm, 3, 11.0f, fade(limb, fadeOut));
    for (int f = 0; f < 4; ++f) {
        // Fingers splay as it reaches and curl shut as it clenches.
        const float angle = (out > 0.05f ? std::atan2(p.grab.y - shoulder.y,
                                                      p.grab.x - shoulder.x)
                                         : 1.9f) +
                            (static_cast<float>(f) - 1.5f) *
                                (0.35f - 0.3f * p.clench);
        const float length = 30.0f - 14.0f * p.clench;
        const SDL_FPoint tip{hand.x + std::cos(angle) * length,
                             hand.y + std::sin(angle) * length};
        const SDL_FPoint bend{hand.x + std::cos(angle) * length * 0.6f,
                              hand.y + std::sin(angle) * length * 0.6f +
                                  8.0f * p.clench};
        const SDL_FPoint finger[3] = {hand, bend, tip};
        c.polyline(finger, 3, 3.0f, fade(limb, fadeOut));
    }

    // The lamp catches only its edges; its eyes are cold, and burn brighter
    // the darker the cave.
    c.setAdditive(true);
    const float edge = 0.2f * std::min(p.light, 1.0f) * fadeOut;
    ellipseArc(c, x - 60.0f, y - 214.0f + breathe, 50.0f, 58.0f, 2.3f, 4.2f,
               4.0f, rgb(255, 190, 130, edge));
    ellipseArc(c, x - 12.0f, y - 160.0f + breathe, 84.0f, 78.0f, 2.6f, 3.9f,
               4.0f, rgb(255, 190, 130, edge * 0.7f));
    const float stare = (0.55f + 0.45f * (1.0f - std::min(p.light, 1.0f))) *
                        fadeOut;
    for (const float eyeX : {-84.0f, -62.0f}) {
        c.glow(x + eyeX, y - 218.0f + breathe, 12.0f, 12.0f,
               rgb(150, 190, 255, 0.5f * stare));
        c.circle(x + eyeX, y - 218.0f + breathe, 2.4f,
                 rgb(220, 236, 255, stare));
    }
    c.setAdditive(false);
}

void drawBeam(Canvas& c, SDL_FPoint from, float angle, float spread,
              float length, Color color)
{
    constexpr int across = 8;
    constexpr int along = 6;
    int index[along + 1][across + 1];
    for (int j = 0; j <= along; ++j) {
        const float t = static_cast<float>(j) / along;
        const float strength =
            std::pow(1.0f - t, 1.6f) * std::min(1.0f, t * 6.0f + 0.2f);
        for (int i = 0; i <= across; ++i) {
            const float s = -1.0f + 2.0f * i / across;
            const float a = angle + s * spread;
            index[j][i] = c.addVertex(from.x + std::cos(a) * length * t,
                                      from.y + std::sin(a) * length * t,
                                      fade(color, strength * (1.0f - s * s)));
        }
    }
    for (int j = 0; j < along; ++j) {
        for (int i = 0; i < across; ++i) {
            c.addTriangle(index[j][i], index[j + 1][i], index[j + 1][i + 1]);
            c.addTriangle(index[j][i], index[j + 1][i + 1], index[j][i + 1]);
        }
    }
}

void drawCardFace(Canvas& c, CardKind kind, bool affordable, float time)
{
    const CardRules& rules = rulesFor(kind);
    const CardLook& look = lookFor(kind);
    const float w = cardWidth;
    const float h = cardHeight;
    const float x = -w * 0.5f;
    const float y = -h * 0.5f;
    const float dim = affordable ? 1.0f : 0.6f;

    // Shadow, border, colored frame and the dark panel inside it.
    c.softRect(x, y + 6.0f, w, h, 14.0f, 18.0f, rgb(0, 0, 0, 0.6f));
    c.roundRect(x, y, w, h, 13.0f, rgb(32, 28, 26), rgb(14, 12, 11));
    c.roundRect(x + 3.0f, y + 3.0f, w - 6.0f, h - 6.0f, 11.0f,
                shade(look.frameTop, dim), shade(look.frameBottom, dim));
    c.roundRect(x + 9.0f, y + 30.0f, w - 18.0f, h - 39.0f, 7.0f,
                shade(rgb(52, 47, 44), dim), shade(rgb(30, 27, 26), dim));
    // The name sits right of the cost gem, shrunk if it's too long to fit.
    constexpr float room = 106.0f;
    const float wide = c.textWidth(rules.name, 11.0f);
    const float size = wide > room ? 11.0f * room / wide : 11.0f;
    c.text(rules.name, 12.0f, y + 17.0f, size, shade(rgb(252, 242, 222), dim),
           Align::Center, 0.15f);

    // The picture.
    c.roundRect(x + 15.0f, y + 36.0f, w - 30.0f, 84.0f, 6.0f,
                shade(look.artTop, dim), shade(look.artBottom, dim));
    c.push();
    c.translate(0.0f, y + 78.0f);
    drawCardArt(c, kind, dim, time);
    c.pop();

    // A small divider, then what the card does.
    c.line(-32.0f, y + 131.0f, 32.0f, y + 131.0f, 1.2f,
           shade(rgb(150, 132, 110, 0.7f), dim));
    c.circle(0.0f, y + 131.0f, 2.6f, shade(rgb(190, 168, 136), dim));
    const std::vector<std::string> lines = c.wrap(rules.text, 10.0f, w - 32);
    float lineY = y + 160.0f - static_cast<float>(lines.size() - 1) * 8.0f;
    for (const std::string& line : lines) {
        c.text(line, 0.0f, lineY, 10.0f, shade(rgb(234, 224, 206), dim),
               Align::Center);
        lineY += 16.0f;
    }

    // The cost, in a gem at the top left; red when it can't be paid.
    const float gx = x + 14.0f;
    const float gy = y + 14.0f;
    c.circle(gx, gy, 17.0f, rgb(20, 16, 12));
    c.ellipse(gx, gy, 14.0f, 14.0f,
              affordable ? rgb(255, 216, 124) : rgb(156, 74, 66),
              affordable ? rgb(212, 124, 36) : rgb(80, 34, 32));
    c.glow(gx - 4.0f, gy - 6.0f, 7.0f, 4.0f, rgb(255, 255, 255, 0.5f));
    c.text(std::to_string(rules.cost), gx, gy + 0.5f, 14.0f,
           affordable ? rgb(48, 26, 8) : rgb(255, 214, 204), Align::Center,
           0.18f);
}

void drawCardBack(Canvas& c)
{
    const float w = cardWidth;
    const float h = cardHeight;
    const float x = -w * 0.5f;
    const float y = -h * 0.5f;
    c.softRect(x, y + 4.0f, w, h, 14.0f, 12.0f, rgb(0, 0, 0, 0.5f));
    c.roundRect(x, y, w, h, 13.0f, rgb(34, 30, 40), rgb(14, 13, 18));
    c.roundRect(x + 6.0f, y + 6.0f, w - 12.0f, h - 12.0f, 9.0f,
                rgb(64, 52, 72), rgb(30, 26, 38));
    c.roundRect(x + 10.0f, y + 10.0f, w - 20.0f, h - 20.0f, 7.0f,
                rgb(36, 31, 44), rgb(20, 18, 26));
    c.circle(0.0f, 0.0f, 30.0f, rgb(96, 74, 48));
    c.circle(0.0f, 0.0f, 26.0f, rgb(24, 21, 28));
    drawFlame(c, 0.0f, 12.0f, 20.0f, 0.0f);
}

void drawFangs(Canvas& c, float x, float y, float size, Color color)
{
    const float s = size;
    curve(c, {x - 0.55f * s, y - 0.3f * s}, {x, y - 0.62f * s},
          {x + 0.55f * s, y - 0.3f * s}, 0.12f * s, color);
    const SDL_FPoint left[3] = {{x - 0.5f * s, y - 0.34f * s},
                                {x - 0.1f * s, y - 0.44f * s},
                                {x - 0.3f * s, y + 0.5f * s}};
    const SDL_FPoint right[3] = {{x + 0.1f * s, y - 0.44f * s},
                                 {x + 0.5f * s, y - 0.34f * s},
                                 {x + 0.3f * s, y + 0.5f * s}};
    c.polygon(left, 3, color);
    c.polygon(right, 3, color);
}

void drawClaws(Canvas& c, float x, float y, float size, Color color)
{
    const float s = size;
    for (int i = -1; i <= 1; ++i) {
        const float dx = static_cast<float>(i) * 0.28f * s;
        curve(c, {x + dx - 0.16f * s, y - 0.46f * s},
              {x + dx + 0.14f * s, y - 0.06f * s},
              {x + dx - 0.04f * s, y + 0.46f * s}, 0.11f * s, color);
    }
}

void drawSnuffed(Canvas& c, float x, float y, float size, float time)
{
    drawFlame(c, x, y + size * 0.45f, size * 0.5f, time);
    c.line(x - 0.42f * size, y - 0.42f * size, x + 0.42f * size,
           y + 0.42f * size, 0.2f * size, rgb(14, 12, 16));
    c.line(x - 0.42f * size, y - 0.42f * size, x + 0.42f * size,
           y + 0.42f * size, 0.1f * size, rgb(244, 236, 218));
}

void drawShield(Canvas& c, float x, float y, float size, Color top,
                Color bottom)
{
    const float s = size;
    const SDL_FPoint rightSide{x + 0.46f * s, y - 0.05f * s};
    const SDL_FPoint leftSide{x - 0.46f * s, y - 0.05f * s};
    const SDL_FPoint point{x, y + 0.56f * s};
    SDL_FPoint outline[17];
    int n = 0;
    outline[n++] = {x - 0.46f * s, y - 0.5f * s};
    outline[n++] = {x + 0.46f * s, y - 0.5f * s};
    for (int i = 0; i <= 6; ++i) {
        outline[n++] = bezier(rightSide, {x + 0.44f * s, y + 0.38f * s},
                              point, i / 6.0f);
    }
    for (int i = 1; i <= 6; ++i) {
        outline[n++] = bezier(point, {x - 0.44f * s, y + 0.38f * s},
                              leftSide, i / 6.0f);
    }
    c.polygon(outline, n, top, bottom);
    outline[n] = outline[0];
    c.polyline(outline, n + 1, 0.07f * s, rgb(16, 20, 30, 0.9f));
    c.line(x - 0.22f * s, y - 0.36f * s, x - 0.22f * s, y + 0.14f * s,
           0.07f * s, rgb(255, 255, 255, 0.28f));
}

void drawFlame(Canvas& c, float x, float y, float size, float time)
{
    const float sway =
        std::sin(time * 7.0f) * 0.08f + std::sin(time * 11.3f) * 0.05f;
    const float stretch = 1.0f + std::sin(time * 9.1f) * 0.07f;
    c.setAdditive(true);
    c.glow(x, y - size * 0.6f, size * 1.7f, size * 1.7f,
           rgb(255, 150, 60, 0.32f));
    c.setAdditive(false);
    flameShape(c, x, y, size, sway, stretch, rgb(255, 118, 32, 0.95f));
    flameShape(c, x, y - size * 0.04f, size * 0.68f, sway * 1.2f, stretch,
               rgb(255, 196, 76));
    flameShape(c, x, y - size * 0.06f, size * 0.36f, sway * 1.4f, stretch,
               rgb(255, 248, 222));
}

void drawRipple(Canvas& c, float x, float y, float radius, Color color)
{
    ellipseArc(c, x, y, radius, radius * 0.22f, 0.0f, 2.0f * pi, 1.4f, color);
}
