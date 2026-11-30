// The cave's life on the card table as time passes, as TableAmbience.h
// says: what comes, and when, and where each speck is at a time; how each
// is made, what blows and deaths throw, and how each is drawn are in
// TableAmbienceDraw.cpp.
#include "TableAmbience.h"
#include <algorithm>   // std::clamp, std::max and std::min, for what comes
                       // and what shows
#include <cmath>       // std::exp, std::lround, std::sin and std::sqrt, for
                       // where a speck is, and when something lands

namespace screen::table
{

namespace
{

// How hard things fall, in units a second each second
constexpr float GRAVITY = 900.0f;

// Where across the scene things fall from the roof, clear of its edges,
// and dust drifts, and how far above the floor the roof is
constexpr float FALLS_LEFT = 120.0f;
constexpr float FALLS_RIGHT = 1240.0f;
constexpr float DRIFTS_LEFT = 140.0f;
constexpr float DRIFTS_RIGHT = 1220.0f;
constexpr float ROOF = 330.0f;

// How many motes of dust drift in the lamplight for each point of Light,
// how far above the floor they drift, at the least and the most, how long
// each lasts, at the least and the most, how long the next in its place
// waits at the most, and how long one the Light has only just let in may
// wait to come
constexpr int MOTES_PER_LIGHT = 3;
constexpr float MOTES_LOWEST = 20.0f;
constexpr float MOTES_HIGHEST = 290.0f;
constexpr Ms MOTE_LEAST = 2500;
constexpr Ms MOTE_MOST = 5000;
constexpr Ms MOTE_GAP = 400;
constexpr Ms MOTE_IN = 1500;

// How long until the next drop falls from the roof, at the least and the
// most, how fast it starts, how many sprays its splash has, and how long
// they last
constexpr Ms DRIPS_LEAST = 900;
constexpr Ms DRIPS_MOST = 2200;
constexpr float DROP_SPEED = 120.0f;
constexpr int SPRAYS = 4;
constexpr Ms SPLASH = 220;

// How long a drop's streak is, at the least and for each unit a second it
// falls
constexpr float DROP_LEAST = 4.0f;
constexpr float DROP_STRETCH = 0.012f;

// How long until the next trickle of grit from the roof, at the least and
// the most, how many specks it has, how far apart they start, how long
// each lasts at the most, and how likely a pebble falls with it
constexpr Ms TRICKLES_LEAST = 2500;
constexpr Ms TRICKLES_MOST = 6000;
constexpr int TRICKLE_SPECKS = 10;
constexpr Ms TRICKLE_APART = 40;
constexpr Ms TRICKLE = 1100;
constexpr float PEBBLE_CHANCE = 0.45f;

// How long the puff of dust a pebble lands in lasts, at the most
constexpr Ms PUFF = 650;

// How many embers rise from the cap lamp each second for each point of
// Light, how long each lasts at the most, and where the lamp is on the
// caver's box, across and down it, in hundredths, as its painting has it
constexpr float EMBERS_PER_LIGHT = 0.7f;
constexpr Ms EMBER = 1000;
constexpr int LAMP_ACROSS = 58;
constexpr int LAMP_DOWN = 4;

// How long ago something may have been made and not be over yet, so a
// jump of the clock makes nothing older
constexpr Ms LONG_AGO = 2000;

// A half turn, for a speck's wander
constexpr float HALF_TURN = 3.14159265f;

// A number to the nearest whole one
int whole(float number)
{
    return static_cast<int>(std::lround(number));
}

// A key for the dice from a time and a number, which tell two things made
// at the same time apart
std::uint64_t keyOf(Ms time, int number)
{
    return static_cast<std::uint64_t>(time) * 64u +
           static_cast<std::uint64_t>(number + 1);
}

// A whole number of milliseconds from a number rolled
Ms ms(float milliseconds)
{
    return static_cast<Ms>(milliseconds);
}

// How long after it starts a speck falling from this high above its floor,
// this fast, lands, with all of gravity on it
Ms landsAfter(float height, float speed)
{
    const float seconds =
        (-speed + std::sqrt(speed * speed + 2.0f * GRAVITY * height)) /
        GRAVITY;
    return ms(seconds * 1000.0f);
}

}

void Ambience::update(const Scene& scene)
{
    // Going back starts it again from then, as the first time does
    if (!started_ || scene.now < last_)
    {
        start(scene);
    }
    comeDrips(scene.now);
    comeTrickles(scene.now);
    comeMotes(scene);
    comeEmbers(scene);
    comeBursts(scene);
    fresh_ = false;
    last_ = scene.now;
    std::erase_if(specks_, [&scene](const Speck& speck)
                  { return speck.born + speck.life <= scene.now; });
}

void Ambience::start(const Scene& scene)
{
    started_ = true;
    fresh_ = true;
    last_ = scene.now;
    specks_.clear();
    Dice dice(seed_, Stream::Drip, keyOf(scene.now, 0));
    nextDrip_ = scene.now + dice.within(0, DRIPS_MOST);
    nextTrickle_ = scene.now + dice.within(0, TRICKLES_MOST);
    embers_ = false;
    nextMote_.assign(
        static_cast<std::size_t>(MOTES_PER_LIGHT * rules::MAX_LIGHT),
        scene.now);
    lit_ = 0;
}

void Ambience::comeDrips(Ms now)
{
    nextDrip_ = std::max(nextDrip_, now - LONG_AGO);
    while (nextDrip_ <= now)
    {
        // A drop falls from the roof to the floor, and splashes there
        const Ms born = nextDrip_;
        Dice dice(seed_, Stream::Drip, keyOf(born, 1));
        const float x = dice.roll(FALLS_LEFT, FALLS_RIGHT);
        const float floor =
            static_cast<float>(FLOOR) + dice.roll(-20.0f, 30.0f);
        const Ms lands = born + landsAfter(ROOF, DROP_SPEED);
        Speck drop =
            made(SpeckKind::Drop, born, lands - born, x, floor - ROOF, dice);
        drop.vy = DROP_SPEED;
        drop.pull = 1.0f;
        drop.floor = floor;
        keep(drop);
        for (int spray = 0; spray < SPRAYS; ++spray)
        {
            Speck speck =
                made(SpeckKind::Splash, lands, SPLASH, x, floor - 1, dice);
            speck.vx = dice.roll(-60.0f, 60.0f);
            speck.vy = dice.roll(-120.0f, -50.0f);
            speck.pull = 1.0f;
            speck.floor = floor;
            speck.size = 3.0f;
            keep(speck);
        }
        nextDrip_ = born + dice.within(DRIPS_LEAST, DRIPS_MOST);
    }
}

void Ambience::comeTrickles(Ms now)
{
    nextTrickle_ = std::max(nextTrickle_, now - LONG_AGO);
    const float roof = static_cast<float>(FLOOR) - ROOF;
    while (nextTrickle_ <= now)
    {
        // A trickle of grit from the roof, a speck at a time, slowed by the
        // air as dust is
        const Ms born = nextTrickle_;
        Dice dice(seed_, Stream::Trickle, keyOf(born, 1));
        const float x = dice.roll(FALLS_LEFT, FALLS_RIGHT);
        for (int at = 0; at < TRICKLE_SPECKS; ++at)
        {
            Speck speck =
                made(SpeckKind::Trickle, born + TRICKLE_APART * at,
                     dice.within(TRICKLE * 6 / 10, TRICKLE),
                     x + dice.roll(-2.0f, 2.0f), roof, dice);
            speck.vx = dice.roll(-8.0f, 8.0f);
            speck.vy = dice.roll(60.0f, 140.0f);
            speck.pull = 0.15f;
            speck.drag = 1.0f;
            speck.size = dice.roll(2.0f, 3.0f);
            speck.swell = 2.0f;
            keep(speck);
        }

        // and sometimes a pebble with it, which lands in a puff
        if (dice.roll(0.0f, 1.0f) < PEBBLE_CHANCE)
        {
            const Ms falls = born + dice.within(100, 300);
            const float floor =
                static_cast<float>(FLOOR) + dice.roll(-20.0f, 30.0f);
            const Ms lands = falls + landsAfter(floor - roof, 40.0f);
            Speck pebble =
                made(SpeckKind::Pebble, falls, lands - falls, x, roof, dice);
            pebble.vy = 40.0f;
            pebble.pull = 1.0f;
            pebble.floor = floor;
            pebble.size = dice.roll(3.0f, 5.0f);
            keep(pebble);
            for (int puff = 0; puff < 3; ++puff)
            {
                Speck dust = made(SpeckKind::Dust, lands,
                                  dice.within(PUFF * 6 / 10, PUFF),
                                  x + dice.roll(-3.0f, 3.0f), floor - 2.0f,
                                  dice);
                dust.vx = dice.roll(-40.0f, 40.0f);
                dust.vy = dice.roll(-20.0f, -4.0f);
                dust.drag = 2.0f;
                dust.size = dice.roll(3.0f, 5.0f);
                dust.swell = 6.0f;
                keep(dust);
            }
        }
        nextTrickle_ = born + dice.within(TRICKLES_LEAST, TRICKLES_MOST);
    }
}

void Ambience::comeMotes(const Scene& scene)
{
    // About three for each point of Light, each in a place of its own,
    // those the Light has only just let in coming a little at a time, or
    // as it starts, already drifting
    const Ms now = scene.now;
    const int lit =
        MOTES_PER_LIGHT * std::clamp(scene.shown.light, 0, rules::MAX_LIGHT);
    for (int place = lit_; place < lit; ++place)
    {
        Dice dice(seed_, Stream::Mote, keyOf(now, place));
        nextMote_[static_cast<std::size_t>(place)] =
            fresh_ ? now - dice.within(0, MOTE_MOST)
                   : now + dice.within(0, MOTE_IN);
    }
    lit_ = lit;
    for (int place = 0; place < lit; ++place)
    {
        Ms& next = nextMote_[static_cast<std::size_t>(place)];
        next = std::max(next, now - MOTE_MOST);
        while (next <= now)
        {
            const Ms born = next;
            Dice dice(seed_, Stream::Mote, keyOf(born, place));
            const Ms life = dice.within(MOTE_LEAST, MOTE_MOST);
            Speck mote = made(SpeckKind::Mote, born, life,
                              dice.roll(DRIFTS_LEFT, DRIFTS_RIGHT),
                              static_cast<float>(FLOOR) -
                                  dice.roll(MOTES_LOWEST, MOTES_HIGHEST),
                              dice);
            mote.vx = dice.roll(-7.0f, 7.0f);
            mote.vy = dice.roll(-5.0f, 3.0f);
            mote.size = dice.roll(1.2f, 2.4f);
            if (born + life > now)
            {
                keep(mote);
            }
            next = born + life + dice.within(0, MOTE_GAP);
        }
    }
}

void Ambience::comeEmbers(const Scene& scene)
{
    // None in the Dark, and none once the caver has fallen
    const Ms now = scene.now;
    const int light = std::clamp(scene.shown.light, 0, rules::MAX_LIGHT);
    if (light == 0 || scene.shown.health <= 0)
    {
        embers_ = false;
        return;
    }
    const float apart =
        1000.0f / (EMBERS_PER_LIGHT * static_cast<float>(light));
    if (!embers_)
    {
        embers_ = true;
        Dice dice(seed_, Stream::Ember, keyOf(now, 0));
        nextEmber_ = now + ms(dice.roll(0.0f, apart));
    }
    nextEmber_ = std::max(nextEmber_, now - EMBER);

    // They rise from the flame on the caver's cap, wherever the caver is
    const draw::Box caver = caverNow(scene);
    const float lampX = static_cast<float>(
        caver.x + caver.width * LAMP_ACROSS / 100);
    const float lampY = static_cast<float>(
        caver.y + caver.height * LAMP_DOWN / 100);
    while (nextEmber_ <= now)
    {
        const Ms born = nextEmber_;
        Dice dice(seed_, Stream::Ember, keyOf(born, 1));
        Speck ember = made(SpeckKind::Ember, born,
                           dice.within(EMBER * 5 / 10, EMBER),
                           lampX + dice.roll(-1.5f, 1.5f), lampY, dice);
        ember.vx = dice.roll(-10.0f, 10.0f);
        ember.vy = dice.roll(-70.0f, -35.0f);
        ember.size = dice.roll(1.5f, 2.6f);
        if (born + ember.life > now)
        {
            keep(ember);
        }
        nextEmber_ = born + std::max<Ms>(1, ms(dice.roll(0.5f, 1.5f) *
                                                apart));
    }
}

SpeckNow Ambience::at(const Speck& speck, Ms now)
{
    // How long it's been going, in seconds and in milliseconds, and how
    // much of its life is over, from 0 to 1
    const auto age = static_cast<float>(now - speck.born);
    float seconds = age / 1000.0f;
    const float over = age / static_cast<float>(speck.life);
    const float fall = GRAVITY * speck.pull;

    // What lands on a floor stays where it landed
    if (speck.floor >= 0.0f && fall > 0.0f && speck.drag <= 0.0f)
    {
        const float height = speck.floor - speck.y;
        const float lands =
            (-speck.vy +
             std::sqrt(std::max(speck.vy * speck.vy + 2.0f * fall * height,
                                0.0f))) /
            fall;
        seconds = std::min(seconds, std::max(lands, 0.0f));
    }

    // Where it is: thrown, falling and slowed by the air, as it was made
    float x = speck.x + speck.vx * seconds;
    float y = speck.y + speck.vy * seconds + fall * seconds * seconds / 2.0f;
    if (speck.drag > 0.0f)
    {
        const float slowed =
            (1.0f - std::exp(-speck.drag * seconds)) / speck.drag;
        const float drift = fall / speck.drag;
        x = speck.x + speck.vx * slowed;
        y = speck.y + drift * seconds + (speck.vy - drift) * slowed;
    }
    if (speck.floor >= 0.0f)
    {
        y = std::min(y, speck.floor);
    }

    // How big it is, and how much of it shows, as its kind says
    const float size = speck.size + speck.swell * seconds;
    const float left = 1.0f - over;
    float shown = left;
    int drawn = whole(size);
    switch (speck.kind)
    {
    case SpeckKind::Mote:
        // It wanders a little as it drifts, and comes and goes
        x += 3.0f * std::sin(age / 700.0f + speck.phase);
        shown = std::sin(HALF_TURN * std::min(over, 1.0f));
        drawn = whole(size * 3.5f);
        break;
    case SpeckKind::Ember:
        // It sways as it rises, and flickers, fading in the second half of
        // its life
        x += 2.0f * std::sin(age / 120.0f + speck.phase);
        shown = std::min(left * 2.0f, 1.0f) *
                (0.75f + 0.25f * std::sin(age / 45.0f + speck.phase));
        drawn = whole(size * 3.5f);
        break;
    case SpeckKind::Drop:
        // A streak, longer the faster it falls
        shown = 1.0f;
        drawn = whole(DROP_LEAST + DROP_STRETCH * (speck.vy + fall * seconds));
        break;
    case SpeckKind::Pebble:
        shown = 1.0f;
        break;
    case SpeckKind::Grit:
        shown = std::min(left * 1.6f, 1.0f);
        break;
    default:
        break;
    }
    return {speck.kind, {whole(x), whole(y)}, drawn,
            std::clamp(whole(shown * 1000.0f), 0, 1000)};
}

std::vector<SpeckNow> Ambience::specksAt(Ms now) const
{
    std::vector<SpeckNow> specks;
    for (const Speck& speck : specks_)
    {
        if (speck.born > now || now >= speck.born + speck.life)
        {
            continue;
        }
        const SpeckNow shown = at(speck, now);
        if (shown.size > 0 && shown.strength > 0)
        {
            specks.push_back(shown);
        }
    }
    return specks;
}

}
