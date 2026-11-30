// From the look survey's Job 5: the cave's life's specks, as
// TableAmbience.h says: their own dice, how each is made and kept, what a
// blow throws and a death crumbles into, how each speck is drawn, in one
// call, and the sparks a blow of the caver's steel strikes where it lands.
#include <algorithm>   // std::clamp, std::max and std::upper_bound, for
                       // what shows and the specks' order
#include <cmath>       // std::cos, std::lround and std::sin, for sparks
#include <optional>    // std::optional, for where a blow lands
#include "TableAmbience.h"
#include "screen/Palette.h"

namespace screen::table
{

namespace
{

// How hard things fall, in units a second each second, as in
// TableAmbience.cpp, for the sparks
constexpr float GRAVITY = 900.0f;

// A half turn, for a speck's wander and a spark's way out
constexpr float HALF_TURN = 3.14159265f;

// The colors the specks are drawn in, under the lamplight, at the strength
// each shows, and the sparks', over it: dust in the lamplight, water, grit
// trickling from the roof, a pebble, an ember, grit, dust, a creature's
// crumbs, and a spark
constexpr draw::Color MOTE_COLOR = {255, 232, 190, 230};
constexpr draw::Color WATER_COLOR = {170, 196, 214, 200};
constexpr draw::Color TRICKLE_COLOR = {186, 168, 140, 180};
constexpr draw::Color PEBBLE_COLOR = {96, 84, 70, 235};
constexpr draw::Color EMBER_COLOR = {255, 196, 104, 255};
constexpr draw::Color GRIT_COLOR = {104, 84, 62, 245};
constexpr draw::Color DUST_COLOR = {206, 188, 160, 170};
constexpr draw::Color CRUMB_COLOR = {214, 200, 176, 220};
constexpr draw::Color SPARK_COLOR = {255, 226, 160, 255};

// How thick a drop's streak is
constexpr int DROP_THICKNESS = 2;

// How long ago a spark was where its streak starts, in seconds, and how far
// the glow at its head reaches
constexpr float SPARK_STREAK = 0.03f;
constexpr int SPARK_GLOW = 6;

// How long the grit a blow throws lasts at the most, long enough to fall
// to the floor, its dust, and a creature's crumbs as it dies, which may
// start this long after its beat
constexpr Ms GRIT = paced(900);
constexpr Ms DUST = paced(650);
constexpr Ms CRUMBS = paced(1100);
constexpr Ms CRUMBLING = paced(200);

// How many specks of grit and of dust a blow throws, how many puffs it
// kicks up at the caver's feet, and how many crumbs, specks of grit and
// puffs a creature crumbles into
constexpr int BLOW_GRIT = 7;
constexpr int BLOW_DUST = 3;
constexpr int KICK_DUST = 3;
constexpr int CRUMB_SPECKS = 12;
constexpr int CRUMB_GRIT = 6;
constexpr int CRUMB_DUST = 4;

// Where a blow lands on the side of whoever it strikes that faces the one
// who struck it, as the first build's did, in hundredths of their box:
// across and down the caver's, at its chest, and an enemy's painted shape,
// halfway down, out from under the card played at it, which waits over its
// middle
constexpr int CAVER_ACROSS = 62;
constexpr int CAVER_DOWN = 40;
constexpr int ENEMY_ACROSS = 20;
constexpr int ENEMY_DOWN = 50;

// How big a creature is, in units, that its crumbs are made for, so
// they're scaled to a smaller or larger one
constexpr float USUAL_SHAPE = 150.0f;

// A key for the dice from a time and a number, which tell two things made
// at the same time apart
std::uint64_t keyOf(Ms time, int number)
{
    return static_cast<std::uint64_t>(time) * 64u +
           static_cast<std::uint64_t>(number + 1);
}

// Whether the enemy at this place is on the table at this time, standing
// or falling
bool isOnTable(const Scene& scene, int who)
{
    return who >= 0 &&
           static_cast<std::size_t>(who) < scene.shown.enemies.size() &&
           enemyBox(scene.shown, static_cast<std::size_t>(who), scene.now)
                   .width > 0;
}

// Where a blow lands on whoever is at this place, at this time, as
// CAVER_ACROSS and ENEMY_ACROSS say, or nowhere if it isn't on the table
std::optional<draw::Point> landingOn(const Scene& scene, int who)
{
    if (who == rules::HERO)
    {
        const draw::Box caver = caverNow(scene);
        return draw::Point{caver.x + caver.width * CAVER_ACROSS / 100,
                           caver.y + caver.height * CAVER_DOWN / 100};
    }
    if (!isOnTable(scene, who))
    {
        return std::nullopt;
    }
    const draw::Box shape =
        enemyPartsNow(scene, static_cast<std::size_t>(who)).figure;
    return draw::Point{shape.x + shape.width * ENEMY_ACROSS / 100,
                       shape.y + shape.height * ENEMY_DOWN / 100};
}

// The floor under whoever is at this place, which a speck falling from it
// lands on: the cave's, or for an enemy further back, its row's
float floorOf(const Scene& scene, int who)
{
    if (who == rules::HERO)
    {
        return static_cast<float>(FLOOR);
    }
    const bool back =
        enemyPartsNow(scene, static_cast<std::size_t>(who)).back;
    return static_cast<float>(back ? FLOOR - BACK_RISE : FLOOR);
}

// The 64 bits mixed so each depends on all of them, as SplitMix64 does
std::uint64_t mixed(std::uint64_t bits)
{
    bits = (bits ^ (bits >> 30)) * 0xBF58476D1CE4E5B9ull;
    bits = (bits ^ (bits >> 27)) * 0x94D049BB133111EBull;
    return bits ^ (bits >> 31);
}

// A number to the nearest whole one
int whole(float number)
{
    return static_cast<int>(std::lround(number));
}

// The color a speck of this kind is drawn in, at full strength
draw::Color colorOf(SpeckKind kind)
{
    switch (kind)
    {
    case SpeckKind::Mote: return MOTE_COLOR;
    case SpeckKind::Drop: return WATER_COLOR;
    case SpeckKind::Splash: return WATER_COLOR;
    case SpeckKind::Trickle: return TRICKLE_COLOR;
    case SpeckKind::Pebble: return PEBBLE_COLOR;
    case SpeckKind::Ember: return EMBER_COLOR;
    case SpeckKind::Grit: return GRIT_COLOR;
    case SpeckKind::Dust: return DUST_COLOR;
    case SpeckKind::Crumb: return CRUMB_COLOR;
    }
    return DUST_COLOR;
}

// How many sparks a blow of this kind strikes
int sparksOf(BlowKind kind)
{
    switch (kind)
    {
    case BlowKind::Swing: return 6;
    case BlowKind::Hammer: return 8;
    case BlowKind::Stab: return 4;
    case BlowKind::Blast: return 10;
    default: return 0;
    }
}

}

Ambience::Ambience(std::uint32_t seed) : seed_(seed)
{
}

Ambience::Dice::Dice(std::uint32_t seed, Stream stream, std::uint64_t key)
    : state_(mixed(mixed(mixed(seed) + static_cast<std::uint64_t>(stream)) +
                   key))
{
}

float Ambience::Dice::roll(float low, float high)
{
    // SplitMix64's next number, its top 24 bits made a share of the way
    state_ += 0x9E3779B97F4A7C15ull;
    const auto top = static_cast<float>(mixed(state_) >> 40);
    return low + (high - low) * top / 16777215.0f;
}

Ms Ambience::Dice::within(Ms least, Ms most)
{
    return least + static_cast<Ms>(roll(0.0f, 1.0f) *
                                   static_cast<float>(most - least));
}

Ambience::Speck Ambience::made(SpeckKind kind, Ms born, Ms life, float x,
                               float y, Dice& dice)
{
    Speck speck;
    speck.kind = kind;
    speck.born = born;
    speck.life = std::max<Ms>(life, 1);
    speck.x = x;
    speck.y = y;
    speck.phase = dice.roll(0.0f, 2.0f * HALF_TURN);
    return speck;
}

void Ambience::keep(const Speck& speck)
{
    // In the order they're made, so they're drawn in the same order
    // however often the cave's life is moved on
    if (specks_.size() >= MOST_SPECKS)
    {
        return;
    }
    const auto later = [](const Speck& one, const Speck& other)
    {
        return one.born < other.born ||
               (one.born == other.born && one.kind < other.kind);
    };
    specks_.insert(
        std::upper_bound(specks_.begin(), specks_.end(), speck, later),
        speck);
}

void Ambience::draw(draw::Canvas& canvas, const Scene& scene) const
{
    for (const SpeckNow& speck : specksAt(scene.now))
    {
        // A drop is a streak, grit and a pebble are squares, and the rest
        // are soft glows, from the look survey's seams an ember's adding its
        // light, so it glows against the lit wall by the lamp
        const draw::Color color = faded(colorOf(speck.kind), speck.strength);
        const draw::Point at = speck.at;
        switch (speck.kind)
        {
        case SpeckKind::Drop:
            canvas.drawLine({at.x, at.y - speck.size}, at, color,
                            DROP_THICKNESS);
            break;
        case SpeckKind::Grit:
        case SpeckKind::Pebble:
            canvas.fillBox({at.x - speck.size / 2, at.y - speck.size / 2,
                            speck.size, speck.size},
                           color);
            break;
        case SpeckKind::Ember:
            canvas.addGlow(at, speck.size, color);
            break;
        default:
            canvas.drawGlow(at, speck.size, color);
            break;
        }
    }
}

void Ambience::comeBursts(const Scene& scene)
{
    // What landed since it last moved on, and not so long ago that it
    // would already be over
    for (const Beat& beat : scene.beats)
    {
        if (beat.start <= last_ || beat.start > scene.now ||
            scene.now - beat.start >= GRIT)
        {
            continue;
        }
        if (isBlow(beat.event))
        {
            throwGrit(scene, beat);
        }
        else if (beat.event.kind == rules::EventKind::Died &&
                 beat.event.who != rules::HERO)
        {
            crumble(scene, beat);
        }
    }
}

void Ambience::throwGrit(const Scene& scene, const Beat& beat)
{
    // It's thrown off the side the blow struck, back toward whoever struck
    // it, and up, falling to the floor
    const int who = beat.event.who;
    const std::optional<draw::Point> lands = landingOn(scene, who);
    if (!lands.has_value())
    {
        return;
    }
    const auto x = static_cast<float>(lands->x);
    const auto y = static_cast<float>(lands->y);
    const float floor = floorOf(scene, who);
    const float away = who == rules::HERO ? 1.0f : -1.0f;
    Dice dice(seed_, Stream::Blow, keyOf(beat.start, who + 1));
    for (int at = 0; at < BLOW_GRIT; ++at)
    {
        Speck grit =
            made(SpeckKind::Grit, beat.start,
                 dice.within(GRIT * 7 / 10, GRIT), x + dice.roll(-6.0f, 6.0f),
                 y + dice.roll(-8.0f, 8.0f), dice);
        grit.vx = away * dice.roll(40.0f, 220.0f);
        grit.vy = dice.roll(-260.0f, -60.0f);
        grit.pull = 1.0f;
        grit.size = dice.roll(2.0f, 4.5f);
        grit.floor = floor + dice.roll(-10.0f, 4.0f);
        keep(grit);
    }
    for (int at = 0; at < BLOW_DUST; ++at)
    {
        Speck dust =
            made(SpeckKind::Dust, beat.start,
                 dice.within(DUST * 6 / 10, DUST), x + dice.roll(-6.0f, 6.0f),
                 y + dice.roll(-8.0f, 8.0f), dice);
        dust.vx = away * dice.roll(40.0f, 90.0f);
        dust.vy = dice.roll(-90.0f, -20.0f);
        dust.pull = 0.15f;
        dust.drag = 2.0f;
        dust.size = dice.roll(5.0f, 9.0f);
        dust.swell = 14.0f;
        keep(dust);
    }

    // A blow at the caver kicks dust up at its feet
    for (int at = 0; who == rules::HERO && at < KICK_DUST; ++at)
    {
        Speck dust =
            made(SpeckKind::Dust, beat.start,
                 dice.within(DUST * 6 / 10, DUST),
                 x + dice.roll(-10.0f, 10.0f), floor - 4.0f, dice);
        dust.vx = dice.roll(-80.0f, 80.0f);
        dust.vy = dice.roll(-50.0f, -10.0f);
        dust.drag = 2.0f;
        dust.size = dice.roll(6.0f, 9.0f);
        dust.swell = 10.0f;
        keep(dust);
    }
}

void Ambience::crumble(const Scene& scene, const Beat& beat)
{
    // Crumbs over its whole shape, a little at a time as it falls, spreading
    // out from its middle, out from under the card played at it, and
    // settling, grit falling to its feet, and a puff of dust there
    const int who = beat.event.who;
    if (!isOnTable(scene, who))
    {
        return;
    }
    const draw::Box shape =
        enemyPartsNow(scene, static_cast<std::size_t>(who)).figure;
    const auto left = static_cast<float>(shape.x);
    const auto top = static_cast<float>(shape.y);
    const auto width = static_cast<float>(shape.width);
    const auto height = static_cast<float>(shape.height);
    const float scale = std::max(width, height) / USUAL_SHAPE;
    const float floor = floorOf(scene, who);
    Dice dice(seed_, Stream::Death, keyOf(beat.start, who));
    for (int at = 0; at < CRUMB_SPECKS + CRUMB_GRIT; ++at)
    {
        const bool grit = at >= CRUMB_SPECKS;
        const Ms life = grit ? GRIT : CRUMBS;
        const Ms born = beat.start + dice.within(0, CRUMBLING);
        const float across = dice.roll(-1.0f, 1.0f);
        Speck speck = made(grit ? SpeckKind::Grit : SpeckKind::Crumb, born,
                           dice.within(life * 6 / 10, life),
                           left + width * (0.5f + 0.45f * across),
                           dice.roll(top, top + height), dice);
        speck.vx = across * dice.roll(20.0f, 80.0f);
        speck.vy = dice.roll(-50.0f, 10.0f);
        speck.pull = grit ? 1.0f : 0.15f;
        speck.drag = grit ? 0.0f : 2.0f;
        speck.size = grit ? dice.roll(2.0f, 4.0f)
                          : dice.roll(6.0f, 11.0f) * scale;
        speck.swell = grit ? 0.0f : 12.0f;
        speck.floor = grit ? floor + dice.roll(-10.0f, 4.0f) : -1.0f;
        keep(speck);
    }
    for (int at = 0; at < CRUMB_DUST; ++at)
    {
        Speck dust = made(SpeckKind::Dust, beat.start,
                          dice.within(CRUMBS * 6 / 10, CRUMBS),
                          left + width * dice.roll(0.2f, 0.8f), floor - 4.0f,
                          dice);
        dust.vx = dice.roll(-70.0f, 70.0f);
        dust.vy = dice.roll(-40.0f, -10.0f);
        dust.drag = 2.0f;
        dust.size = dice.roll(8.0f, 12.0f) * scale;
        dust.swell = 10.0f;
        keep(dust);
    }
}

void drawSparks(draw::Canvas& canvas, BlowKind kind, const BlowPath& path,
                int after)
{
    // Thrown on the way the blow went, up and out, each its own way, from
    // a number of where it landed, so a blow always strikes the same, and
    // falling, all fading as the mark does; from the look survey's seams,
    // only from the caver's tools, as the first build's were
    const int count = path.byCaver ? sparksOf(kind) : 0;
    const int fade = 1000 - std::clamp(after, 0, 1000);
    if (count == 0 || fade <= 0)
    {
        return;
    }
    const draw::Color color = faded(SPARK_COLOR, std::min(1000, fade * 2));
    const float side = path.to.x >= path.from.x ? 1.0f : -1.0f;
    const float seconds = static_cast<float>(IMPACT) *
                          static_cast<float>(after) / 1000000.0f;
    std::uint64_t bits = mixed(static_cast<std::uint64_t>(
        path.to.x * 7919 + path.to.y * 104729 + static_cast<int>(kind)));
    for (int spark = 0; spark < count; ++spark)
    {
        bits = mixed(bits + 0x9E3779B97F4A7C15ull);
        const auto first = static_cast<float>(bits & 0xFFFFu) / 65535.0f;
        const auto second =
            static_cast<float>((bits >> 16) & 0xFFFFu) / 65535.0f;
        const float degrees =
            -70.0f + 120.0f * (static_cast<float>(spark) + first) /
                         static_cast<float>(count);
        const float speed = 160.0f + 280.0f * second;
        const float angle = degrees * HALF_TURN / 180.0f;
        const auto at = [&](float time)
        {
            return draw::Point{
                whole(static_cast<float>(path.to.x) +
                      side * speed * std::cos(angle) * time),
                whole(static_cast<float>(path.to.y) +
                      speed * std::sin(angle) * time +
                      GRAVITY * time * time / 2.0f)};
        };

        // A short streak behind it, and a glow at its head, from the look
        // survey's seams adding its light, so it glows against the lit wall
        const draw::Point head = at(seconds);
        canvas.drawLine(at(std::max(seconds - SPARK_STREAK, 0.0f)), head,
                        color, 2);
        canvas.addGlow(head, SPARK_GLOW, color);
    }
}

}
