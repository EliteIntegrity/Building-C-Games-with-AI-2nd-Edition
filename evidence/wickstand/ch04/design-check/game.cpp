// The rules of Wickstand: spawning, fighting, sparks, upgrades and light.
#include "game.h"

#include <algorithm>

namespace {

// How far the light reaches at the start of a run, before upgrades.
constexpr float kLightStart = 150.0f;
// How far the light reaches at the end of a run, before upgrades.
constexpr float kLightEnd = 58.0f;
// How far the light reaches on the title, with the wick turned down.
constexpr float kLightTitle = 46.0f;
// How long the lamp takes to flare up as a run begins, in seconds.
constexpr float kLightingTime = 1.1f;
// The chamber's radius, before its walls wander in and out.
constexpr float kChamberRadius = 1050.0f;
// The most creatures allowed in the chamber at once.
constexpr size_t kMaxCreatures = 300;
// The size of the grid cells that crawlers are sorted into.
constexpr float kCell = 24.0f;
// How many grid cells there are along each side of the grid.
constexpr int kGridSide = 113;
// The times, in seconds, when crawlers close in from every side.
constexpr float kWaveTimes[] = {150.0f, 300.0f, 450.0f, 540.0f};
// How many times in a run the crawlers close in.
constexpr int kWaveCount = 4;
// How long a glowcap lasts before it withers, in seconds.
constexpr float kGlowcapLife = 50.0f;
// How long the cards ignore presses after they appear, against misclicks.
constexpr float kCardLock = 0.4f;
// How long the caver is safe after being hit, in seconds.
constexpr float kHurtTime = 0.8f;
// The most particles kept at once.
constexpr size_t kMaxParticles = 1600;
// The most floor marks kept at once.
constexpr size_t kMaxMarks = 700;
// The steps, in semitones, that spark chimes climb as sparks come in.
constexpr int kChime[] = {0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24, 26, 28};
// How many steps the spark chimes have.
constexpr int kChimeSteps = 13;

// Returns how many sparks it takes to go up from a level.
int sparksToLevel(int level) {
    auto l = static_cast<float>(level - 1);
    return static_cast<int>(5.0f + 3.0f * l + 0.25f * l * l);
}

// Eases from 0 to 1, overshooting a little before it settles.
float easeOutBack(float t) {
    t = clampf(t, 0.0f, 1.0f) - 1.0f;
    return 1.0f + t * t * (2.70158f * t + 1.70158f);
}

// Removes item i from a list by moving the last item into its place.
template <typename T>
void swapRemove(std::vector<T>& list, size_t i) {
    list[i] = list.back();
    list.pop_back();
}

// Returns the grid cell a point falls in, or -1 if it's off the grid.
int cellOf(Vec2 p, int& cx, int& cy) {
    const float half = kCell * kGridSide * 0.5f;
    cx = static_cast<int>((p.x + half) / kCell);
    cy = static_cast<int>((p.y + half) / kCell);
    if (cx < 0 || cy < 0 || cx >= kGridSide || cy >= kGridSide) {
        return -1;
    }
    return cy * kGridSide + cx;
}

} // namespace

// Returns where one of the offered upgrades' cards sits in the view.
Box cardBox(int index, int count) {
    const float w = 156.0f;
    const float h = 176.0f;
    const float gap = 16.0f;
    float total = static_cast<float>(count) * w +
                  static_cast<float>(count - 1) * gap;
    float x = (kViewW - total) * 0.5f + static_cast<float>(index) * (w + gap);
    return {x, 98.0f, w, h};
}

// Builds a chamber for the title screen, starting from a seed.
Game::Game(uint64_t seed)
    : rng(seed), fx(seed * 0x9e3779b97f4a7c15ull + 1u) {
    gridHead.assign(static_cast<size_t>(kGridSide * kGridSide), -1);
    buildChamber();
    stats = statsFor(levels);
    caver.health = stats.maxHealth;
    caver.shownHealth = stats.maxHealth;
    lamp = caver.pos;
    addLurkers();
}

// Lays out a new chamber: its walls, stalagmites and floor.
void Game::buildChamber() {
    for (int k = 0; k < 5; ++k) {
        wallAmp[k] = rng.range(20.0f, 64.0f) / (1.0f + 0.45f * k);
        wallPhase[k] = rng.range(0.0f, 2.0f * kPi);
    }

    pillars.clear();
    for (int tries = 0; tries < 600 && pillars.size() < 48; ++tries) {
        float r = rng.chance(0.18f) ? rng.range(18.0f, 28.0f)
                                    : rng.range(7.0f, 14.0f);
        Vec2 p = rng.direction() * (std::sqrt(rng.unit()) * kChamberRadius);
        if (length(p) < 120.0f + r || !insideChamber(p, r + 36.0f)) {
            continue;
        }
        if (inPillar(p, r + 56.0f)) {
            continue;
        }
        pillars.push_back({p, r, rng.next()});
    }

    decals.clear();
    remains.clear();
    remainsSeen.clear();
    for (int i = 0; i < 2600; ++i) {
        float spread = std::sqrt(rng.unit()) * (kChamberRadius + 200.0f);
        Vec2 p = rng.direction() * spread;
        if (!insideChamber(p, 3.0f) || inPillar(p, 3.0f)) {
            continue;
        }
        float roll = rng.unit();
        DecalKind kind = DecalKind::Bones;
        if (roll < 0.38f) {
            kind = DecalKind::Pebbles;
        } else if (roll < 0.60f) {
            kind = DecalKind::Crack;
        } else if (roll < 0.80f) {
            kind = DecalKind::Rubble;
        } else if (roll < 0.90f) {
            kind = DecalKind::Puddle;
        } else if (roll < 0.975f) {
            kind = DecalKind::Fungus;
        }
        decals.push_back({kind, p, rng.range(0.0f, 2.0f * kPi), rng.next()});
    }
    // Rocks that have fallen and gathered at the foot of the wall.
    for (int i = 0; i < 260; ++i) {
        float a = rng.range(0.0f, 2.0f * kPi);
        Vec2 p = fromAngle(a) * (wallRadius(a) - rng.range(3.0f, 16.0f));
        decals.push_back({DecalKind::Rubble, p, a, rng.next()});
    }
    // Someone else came this way once, and stayed.
    for (int i = 0; i < 2; ++i) {
        for (int tries = 0; tries < 60; ++tries) {
            Vec2 p = rng.direction() * rng.range(260.0f, 760.0f);
            if (!insideChamber(p, 30.0f) || inPillar(p, 24.0f)) {
                continue;
            }
            remains.push_back(static_cast<int>(decals.size()));
            remainsSeen.push_back(false);
            decals.push_back({DecalKind::Remains, p, 0.0f, rng.next()});
            break;
        }
    }
}

// Sets a few creatures lurking in the dark, for the title screen.
void Game::addLurkers() {
    creatures.clear();
    for (int i = 0; i < 7; ++i) {
        Vec2 p = rng.direction() * rng.range(80.0f, 150.0f);
        if (inPillar(p, 10.0f)) {
            continue;
        }
        addCrawler(p, false);
        creatures.back().timer = length(p);
        creatures.back().turn = rng.chance(0.5f) ? 1.0f : -1.0f;
    }
}

// Starts a new run from the beginning, in a new chamber.
void Game::startRun() {
    buildChamber();
    levels.fill(0);
    stats = statsFor(levels);
    caver = Caver{};
    caver.health = stats.maxHealth;
    caver.shownHealth = stats.maxHealth;
    caver.swingIn = 0.4f;
    lamp = caver.pos;
    creatures.clear();
    sparks.clear();
    glowcaps.clear();
    particles.clear();
    marks.clear();
    flashes.clear();
    swings = {};
    tally = Tally{};
    runTime = 0.0f;
    spawnDebt = 0.0f;
    nextWave = 0;
    level = 1;
    gathered = 0;
    needed = sparksToLevel(1);
    pendingLevels = 0;
    combo = 0;
    comboTimer = 0.0f;
    shake = 0.0f;
    hurtGlow = 0.0f;
    flare = 0.0f;
    backswingIn = -1.0f;
    dripIn = 1.0f;
    beatIn = 0.0f;
    sizzleIn = 0.0f;
    banner.clear();
    bannerAge = 99.0f;
    phase = Phase::Lighting;
    phaseTime = 0.0f;
    cue(Sound::Strike);
}

// Moves the game on by dt seconds, with the caver steered by move.
void Game::update(float dt, Vec2 move) {
    dt = clampf(dt, 0.0f, 0.05f);
    clock += dt;
    phaseTime += dt;
    sparkCues = 0;
    switch (phase) {
    case Phase::Title:
        moveCreatures(dt);
        tickEffects(dt);
        drip(dt);
        break;
    case Phase::Lighting:
        moveCaver(dt, move);
        tickEffects(dt);
        drip(dt);
        if (phaseTime >= kLightingTime) {
            phase = Phase::Playing;
            phaseTime = 0.0f;
        }
        break;
    case Phase::Playing:
        runTime += dt;
        moveCaver(dt, move);
        spawn(dt);
        moveCreatures(dt);
        recycle();
        touchCaver();
        swingPick(dt);
        scorch(dt);
        moveSparks(dt);
        moveGlowcaps(dt);
        clearDead();
        tickEffects(dt);
        drip(dt);
        heartbeat(dt);
        explore();
        if (stats.regen > 0.0f && caver.health > 0.0f) {
            caver.health = std::min(stats.maxHealth,
                                    caver.health + stats.regen * dt);
        }
        if (caver.health <= 0.0f) {
            fall();
        } else if (runTime >= kRunLength) {
            win();
        } else if (pendingLevels > 0) {
            openChoice();
        }
        break;
    case Phase::Choosing:
    case Phase::Paused:
        break;
    case Phase::Falling:
        moveCreatures(dt);
        clearDead();
        tickEffects(dt);
        lamp = lerpv(lamp, dropSpot, approach(5.0f, dt));
        if (phaseTime >= 3.4f) {
            showResults();
        }
        break;
    case Phase::Ending:
        moveCaver(dt, move);
        moveCreatures(dt);
        moveSparks(dt);
        clearDead();
        tickEffects(dt);
        drip(dt);
        if (phaseTime >= 4.5f) {
            showResults();
        }
        break;
    case Phase::Results:
        moveCreatures(dt);
        tickEffects(dt);
        drip(dt);
        break;
    }
}

// Moves the caver, and leaves footprints.
void Game::moveCaver(float dt, Vec2 move) {
    float push = length(move);
    if (push > 1.0f) {
        move = move * (1.0f / push);
        push = 1.0f;
    }
    caver.vel = lerpv(caver.vel, move * stats.speed, approach(18.0f, dt));
    caver.pos += (caver.vel + caver.knock) * dt;
    caver.knock *= std::exp(-10.0f * dt);
    keepInside(caver.pos, kCaverRadius);
    if (push > 0.2f) {
        float want = angleOf(move);
        caver.facing += angleDiff(caver.facing, want) * approach(16.0f, dt);
    }

    float moved = length(caver.vel) * dt;
    caver.stride += moved;
    caver.stepIn -= moved;
    if (caver.stepIn <= 0.0f && moved > 0.0f) {
        caver.stepIn += 7.0f;
        caver.foot = -caver.foot;
        Vec2 side = perp(fromAngle(caver.facing)) * (2.2f * caver.foot);
        Mark print;
        print.kind = MarkKind::Foot;
        print.pos = caver.pos + side;
        print.angle = caver.facing;
        print.life = 14.0f;
        marks.push_back(print);
        if (caver.foot > 0 && fx.chance(0.5f)) {
            addDust(caver.pos + side, 2.0f);
        }
    }
    caver.hurt = std::max(0.0f, caver.hurt - dt);
    lamp = caver.pos;
}

// Brings creatures out of the dark as the minutes pass.
void Game::spawn(float dt) {
    float m = runTime / 60.0f;
    float rate = 0.8f + 0.34f * m + 0.022f * m * m;
    if (runTime > kWaveTimes[kWaveCount - 1]) {
        rate *= 1.25f;
    }
    spawnDebt += rate * dt;
    while (spawnDebt >= 1.0f) {
        spawnDebt -= 1.0f;
        if (creatures.size() >= kMaxCreatures) {
            continue;
        }
        float bats = clampf((runTime - 40.0f) / 200.0f, 0.0f, 1.0f) * 0.28f;
        float elders = clampf((runTime - 210.0f) / 240.0f, 0.0f, 1.0f) * 0.08f;
        float roll = rng.unit();
        if (roll < bats) {
            addBat(darkSpot(40.0f, 120.0f));
        } else {
            addCrawler(darkSpot(14.0f, 70.0f), roll < bats + elders);
        }
    }

    if (nextWave < kWaveCount && runTime >= kWaveTimes[nextWave]) {
        closeIn(10 + 6 * nextWave);
        announce(nextWave == kWaveCount - 1 ? "The last minute"
                                            : "They come from every side");
        cue(Sound::Rumble);
        shake = std::max(shake, 3.0f);
        ++nextWave;
    }
}

// Sends a ring of crawlers in from every side at once.
void Game::closeIn(int count) {
    float r = lightRadius() + 34.0f;
    float start = rng.range(0.0f, 2.0f * kPi);
    for (int i = 0; i < count; ++i) {
        if (creatures.size() >= kMaxCreatures) {
            break;
        }
        float a = start + static_cast<float>(i) * 2.0f * kPi / count;
        a += rng.range(-0.05f, 0.05f);
        Vec2 p = caver.pos + fromAngle(a) * (r + rng.range(0.0f, 10.0f));
        if (!insideChamber(p, 10.0f) || inPillar(p, 6.0f)) {
            continue;
        }
        addCrawler(p, false);
        // They gather, watching, before they rush in all together.
        creatures.back().wait = 1.6f + rng.range(0.0f, 0.4f);
    }
}

// Finds a place in the dark, just beyond the light, for a creature.
Vec2 Game::darkSpot(float minExtra, float maxExtra) {
    float light = lightRadius();
    // Half the time, a caver on the move meets things coming the other way,
    // so running off into the dark is no escape.
    bool moving = lengthSq(caver.vel) > 400.0f;
    float heading = angleOf(caver.vel);
    for (int tries = 0; tries < 12; ++tries) {
        float d = light + rng.range(minExtra, maxExtra);
        float a = moving && rng.chance(0.5f)
                      ? heading + rng.range(-1.0f, 1.0f)
                      : rng.range(0.0f, 2.0f * kPi);
        Vec2 p = caver.pos + fromAngle(a) * d;
        if (insideChamber(p, 12.0f) && !inPillar(p, 6.0f)) {
            return p;
        }
    }
    // Hemmed in by the wall, so come from the middle of the chamber.
    Vec2 in = normalized(-caver.pos);
    if (lengthSq(in) < 0.5f) {
        in = {1.0f, 0.0f};
    }
    Vec2 p = caver.pos + in * (light + minExtra);
    keepInside(p, 8.0f);
    return p;
}

// Adds a Pale Crawler at a point.
void Game::addCrawler(Vec2 p, bool big) {
    float m = runTime / 60.0f;
    Creature c;
    c.kind = Kind::Crawler;
    c.big = big;
    c.pos = p;
    c.radius = big ? 8.5f : 5.0f;
    c.maxHealth = (9.0f + 2.0f * m) * (big ? 4.5f : 1.0f);
    c.health = c.maxHealth;
    c.speed = (30.0f + 1.4f * m) * (big ? 0.7f : 1.0f) *
              rng.range(0.9f, 1.12f);
    c.damage = (4.0f + 0.3f * m) * (big ? 1.3f : 1.0f);
    Vec2 back = normalized(p - caver.pos);
    for (int i = 0; i < 3; ++i) {
        c.body[i] = p + back * (c.radius * 0.8f * static_cast<float>(i + 1));
    }
    c.stride = fx.range(0.0f, 10.0f);
    c.blink = fx.range(0.0f, 10.0f);
    creatures.push_back(c);
}

// Adds a Drip Bat at a point.
void Game::addBat(Vec2 p) {
    float m = runTime / 60.0f;
    ++batsMade;
    Creature c;
    c.kind = Kind::Bat;
    c.pos = p;
    c.radius = 4.0f;
    c.maxHealth = 5.0f + 1.8f * m;
    c.health = c.maxHealth;
    c.speed = (70.0f + 2.0f * m) * rng.range(0.9f, 1.1f);
    c.damage = 3.5f + 0.2f * m;
    c.vel = normalized(caver.pos - p) * (c.speed * 0.5f);
    c.turn = rng.chance(0.5f) ? 1.0f : -1.0f;
    c.dripIn = fx.range(1.0f, 4.0f);
    c.stride = fx.range(0.0f, 10.0f);
    c.blink = fx.range(0.0f, 10.0f);
    creatures.push_back(c);
}

// Moves every creature, and keeps them from piling up.
void Game::moveCreatures(float dt) {
    float light = lightRadius();
    for (Creature& c : creatures) {
        if (c.dead) {
            continue;
        }
        if (c.kind == Kind::Crawler) {
            moveCrawler(c, dt, light);
        } else {
            moveBat(c, dt);
        }
        c.flash = std::max(0.0f, c.flash - dt);
        c.burning = std::max(0.0f, c.burning - dt);
        c.blink += dt;
    }
    separate();
    for (Creature& c : creatures) {
        if (c.dead || c.kind != Kind::Crawler) {
            continue;
        }
        keepInside(c.pos, c.radius);
        // Drag the body segments along behind the head.
        Vec2 lead = c.pos;
        float gap = c.radius * 0.8f;
        for (Vec2& segment : c.body) {
            Vec2 d = segment - lead;
            float len = length(d);
            if (len > gap) {
                segment = lead + d * (gap / len);
            }
            lead = segment;
        }
    }
}

// Brings creatures left far behind back out of the dark near the caver,
// so the swarm can't simply be outrun.
void Game::recycle() {
    float far = lightRadius() + 240.0f;
    int moved = 0;
    for (Creature& c : creatures) {
        if (moved >= 4 || c.dead || distanceSq(c.pos, caver.pos) < far * far) {
            continue;
        }
        Vec2 p = darkSpot(20.0f, 80.0f);
        Vec2 back = normalized(p - caver.pos);
        c.pos = p;
        c.vel = {};
        c.knock = {};
        for (int i = 0; i < 3; ++i) {
            float behind = c.radius * 0.8f * static_cast<float>(i + 1);
            c.body[i] = p + back * behind;
        }
        c.move = BatMove::Approach;
        ++moved;
    }
}

// Moves one crawler towards the caver, or away at the end.
void Game::moveCrawler(Creature& c, float dt, float light) {
    Vec2 to = caver.pos - c.pos;
    float d = length(to);
    Vec2 dir = d > 0.01f ? to * (1.0f / d) : Vec2{1.0f, 0.0f};
    Vec2 want;
    switch (phase) {
    case Phase::Title:
        // Lurk at the edge of the light, circling slowly.
        want = perp(dir) * (c.speed * 0.25f * c.turn) +
               dir * ((d - c.timer) * 0.4f);
        break;
    case Phase::Falling:
    case Phase::Results:
        // Close in on the fallen caver, then wait.
        if (d > kCaverRadius + c.radius + 4.0f) {
            want = dir * (c.speed * 0.5f);
        }
        break;
    case Phase::Ending:
        want = -dir * (c.speed * 2.5f);
        if (d > light + 150.0f) {
            c.dead = true;
        }
        break;
    default: {
        if (c.wait > 0.0f) {
            c.wait -= dt;
            break;
        }
        // They hate the light: they hurry through the dark, then creep.
        float pace = d < light ? 0.8f : 1.35f;
        want = steer(c.pos, dir, c.radius) * (c.speed * pace);
        break;
    }
    }
    c.vel = lerpv(c.vel, want, approach(5.0f, dt));
    c.pos += (c.vel + c.knock) * dt;
    c.knock *= std::exp(-9.0f * dt);
    c.stride += length(c.vel) * dt;
}

// Moves one bat through its approach, hover, dive and wheel.
void Game::moveBat(Creature& c, float dt) {
    Vec2 to = caver.pos - c.pos;
    float d = length(to);
    Vec2 dir = d > 0.01f ? to * (1.0f / d) : Vec2{1.0f, 0.0f};
    // A hovering bat beats its wings hard, getting ready to dive.
    c.stride += c.move == BatMove::Hover ? dt * 1.8f : dt;
    if (phase == Phase::Ending) {
        c.vel = lerpv(c.vel, -dir * (c.speed * 1.8f), approach(3.0f, dt));
        if (d > lightRadius() + 150.0f) {
            c.dead = true;
        }
    } else if (phase == Phase::Falling || phase == Phase::Results) {
        // Circle overhead.
        Vec2 want = perp(dir) * (c.speed * 0.5f * c.turn) +
                    dir * ((d - 40.0f) * 0.8f);
        c.vel = lerpv(c.vel, want, approach(2.0f, dt));
    } else if (c.move == BatMove::Approach) {
        float sway = std::sin(c.stride * 2.6f + c.blink) * 0.75f;
        Vec2 want = normalized(dir + perp(dir) * sway) * c.speed;
        c.vel = lerpv(c.vel, want, approach(3.2f, dt));
        if (d < 76.0f) {
            // Hang in the air a moment first, with a squeak, so the
            // caver has a chance to step aside.
            c.move = BatMove::Hover;
            c.timer = 0.4f;
            if (fx.chance(0.6f)) {
                cue(Sound::Squeak, panFor(c.pos), 1.0f, fx.range(0.9f, 1.2f));
            }
        }
    } else if (c.move == BatMove::Hover) {
        c.vel = lerpv(c.vel, dir * (c.speed * 0.15f), approach(8.0f, dt));
        c.swoop = dir;
        c.timer -= dt;
        if (c.timer <= 0.0f) {
            c.move = BatMove::Swoop;
            c.timer = 0.55f;
        }
    } else if (c.move == BatMove::Swoop) {
        c.vel = lerpv(c.vel, c.swoop * (c.speed * 1.9f), approach(9.0f, dt));
        c.timer -= dt;
        if (c.timer <= 0.0f) {
            c.move = BatMove::Wheel;
            c.timer = rng.range(0.5f, 1.0f);
            c.turn = rng.chance(0.5f) ? 1.0f : -1.0f;
        }
    } else {
        // Wheel round in a wide turn before coming back.
        float spin = c.turn * 3.3f * dt;
        float cs = std::cos(spin);
        float sn = std::sin(spin);
        Vec2 v = c.vel;
        c.vel = {v.x * cs - v.y * sn, v.x * sn + v.y * cs};
        float speed = length(c.vel);
        float want = lerpf(speed, c.speed * 1.1f, approach(4.0f, dt));
        c.vel = c.vel * (want / std::max(speed, 1.0f));
        c.timer -= dt;
        if (c.timer <= 0.0f) {
            c.move = BatMove::Approach;
        }
    }
    c.pos += (c.vel + c.knock) * dt;
    c.knock *= std::exp(-7.0f * dt);

    float len = length(c.pos);
    float limit = wallRadius(angleOf(c.pos)) - 12.0f;
    if (len > limit) {
        c.pos = c.pos * (limit / len);
        if (c.move == BatMove::Swoop) {
            c.move = BatMove::Wheel;
            c.timer = 0.5f;
        }
    }

    // Drip Bats are always wet, and drops fall from them as they fly.
    c.dripIn -= dt;
    if (c.dripIn <= 0.0f) {
        c.dripIn = fx.range(1.5f, 4.0f);
        if (d < lightRadius() * 1.3f) {
            Particle drop;
            drop.kind = Bit::Drop;
            drop.pos = c.pos;
            drop.height = 8.0f;
            drop.life = 2.0f;
            drop.color = 0xb8d0e8;
            particles.push_back(drop);
        }
    }
}

// Turns a direction aside when a stalagmite is in the way.
Vec2 Game::steer(Vec2 pos, Vec2 dir, float radius) const {
    for (const Pillar& p : pillars) {
        Vec2 to = p.pos - pos;
        float ahead = dot(to, dir);
        if (ahead <= 0.0f || ahead > p.radius + radius + 28.0f) {
            continue;
        }
        float side = to.x * dir.y - to.y * dir.x;
        if (std::fabs(side) > p.radius + radius + 3.0f) {
            continue;
        }
        Vec2 away = perp(dir) * (side > 0.0f ? 1.0f : -1.0f);
        return normalized(dir + away * 1.4f);
    }
    return dir;
}

// Pushes crawlers apart so they crowd instead of stacking.
void Game::separate() {
    const int n = static_cast<int>(creatures.size());
    gridNext.assign(static_cast<size_t>(n), -1);
    std::fill(gridHead.begin(), gridHead.end(), -1);
    int cx = 0;
    int cy = 0;
    for (int i = 0; i < n; ++i) {
        const Creature& c = creatures[i];
        if (c.dead || c.kind != Kind::Crawler) {
            continue;
        }
        int cell = cellOf(c.pos, cx, cy);
        if (cell < 0) {
            continue;
        }
        gridNext[i] = gridHead[cell];
        gridHead[cell] = i;
    }
    for (int i = 0; i < n; ++i) {
        Creature& a = creatures[i];
        if (a.dead || a.kind != Kind::Crawler || cellOf(a.pos, cx, cy) < 0) {
            continue;
        }
        for (int oy = -1; oy <= 1; ++oy) {
            for (int ox = -1; ox <= 1; ++ox) {
                int x = cx + ox;
                int y = cy + oy;
                if (x < 0 || y < 0 || x >= kGridSide || y >= kGridSide) {
                    continue;
                }
                for (int j = gridHead[y * kGridSide + x]; j >= 0;
                     j = gridNext[j]) {
                    if (j <= i) {
                        continue;
                    }
                    Creature& b = creatures[j];
                    Vec2 d = b.pos - a.pos;
                    float gap = (a.radius + b.radius) * 0.9f;
                    float d2 = lengthSq(d);
                    if (d2 >= gap * gap) {
                        continue;
                    }
                    float len = std::sqrt(d2);
                    Vec2 n1 = len > 1e-4f ? d * (1.0f / len) : Vec2{1, 0};
                    float overlap = gap - len;
                    float ra = a.radius * a.radius;
                    float rb = b.radius * b.radius;
                    float share = rb / (ra + rb);
                    a.pos -= n1 * (overlap * share);
                    b.pos += n1 * (overlap * (1.0f - share));
                }
            }
        }
    }
}

// Pushes a circle out of the stalagmites and back inside the walls.
void Game::keepInside(Vec2& pos, float radius) const {
    for (const Pillar& p : pillars) {
        Vec2 d = pos - p.pos;
        float gap = p.radius + radius;
        float d2 = lengthSq(d);
        if (d2 >= gap * gap) {
            continue;
        }
        float len = std::sqrt(d2);
        Vec2 out = len > 1e-4f ? d * (1.0f / len) : Vec2{1.0f, 0.0f};
        pos = p.pos + out * gap;
    }
    float len = length(pos);
    float limit = wallRadius(angleOf(pos)) - radius;
    if (len > limit && len > 0.0f) {
        pos = pos * (limit / len);
    }
}

// Says whether a point is inside, or close to, a stalagmite.
bool Game::inPillar(Vec2 p, float margin) const {
    for (const Pillar& pillar : pillars) {
        float gap = pillar.radius + margin;
        if (distanceSq(p, pillar.pos) < gap * gap) {
            return true;
        }
    }
    return false;
}

// Returns how far the chamber wall is from the middle, at an angle.
float Game::wallRadius(float angle) const {
    float r = kChamberRadius;
    for (int k = 0; k < 5; ++k) {
        r += wallAmp[k] * std::sin(static_cast<float>(k + 2) * angle +
                                   wallPhase[k]);
    }
    return r;
}

// Says whether the whole of a circle is inside the chamber walls.
bool Game::insideChamber(Vec2 p, float margin) const {
    return length(p) < wallRadius(angleOf(p)) - margin;
}

// Hurts the caver when creatures touch it.
void Game::touchCaver() {
    for (Creature& c : creatures) {
        if (c.dead) {
            continue;
        }
        Vec2 d = c.pos - caver.pos;
        float reach = kCaverRadius + c.radius;
        float d2 = lengthSq(d);
        if (d2 >= reach * reach) {
            continue;
        }
        float len = std::sqrt(d2);
        Vec2 away = len > 0.01f ? d * (1.0f / len) : Vec2{1.0f, 0.0f};
        if (c.kind == Kind::Crawler) {
            c.pos = caver.pos + away * reach;
        }
        if (caver.hurt > 0.0f) {
            continue;
        }
        // Measuring only: who did the damage, and a bat's move then.
        float dealt = std::min(caver.health, c.damage);
        if (c.kind == Kind::Bat) {
            hurtByBats += dealt;
            ++batHitsByMove[static_cast<int>(c.move)];
        } else if (c.big) {
            hurtByElders += dealt;
        } else {
            hurtByCrawlers += dealt;
        }
        caver.health = std::max(0.0f, caver.health - c.damage);
        caver.hurt = kHurtTime;
        caver.knock = -away * 110.0f;
        c.knock += away * 120.0f;
        if (c.kind == Kind::Bat) {
            c.move = BatMove::Wheel;
            c.timer = 0.8f;
        }
        shake = std::max(shake, 4.5f);
        hurtGlow = 1.0f;
        cue(Sound::Hurt, panFor(c.pos));
        for (int i = 0; i < 5; ++i) {
            addDust(caver.pos + fx.direction() * 4.0f, 2.5f);
        }
        if (caver.health <= 0.0f) {
            break;
        }
    }
}

// Swings the pick at the nearest creature when it's ready.
void Game::swingPick(float dt) {
    if (backswingIn >= 0.0f) {
        backswingIn -= dt;
        if (backswingIn < 0.0f) {
            strike(backswingAngle, 1);
        }
    }
    caver.swingIn -= dt;
    if (caver.swingIn > 0.0f) {
        return;
    }
    int target = nearestCreature(stats.reach);
    if (target < 0) {
        caver.swingIn = 0.0f;
        return;
    }
    float angle = angleOf(creatures[target].pos - caver.pos);
    strike(angle, 0);
    caver.swingIn = stats.swingEvery;
    if (stats.backswing) {
        backswingIn = 0.16f;
        backswingAngle = angle + kPi;
    }
}

// Swings the pick one way, hitting everything in its arc.
void Game::strike(float angle, int slot) {
    Swing& s = swings[slot];
    s.age = 0.0f;
    s.angle = angle;
    s.arc = stats.arc;
    s.reach = stats.reach;
    sweepSide = -sweepSide;
    s.sweep = sweepSide;

    int hits = 0;
    for (Creature& c : creatures) {
        if (c.dead) {
            continue;
        }
        Vec2 to = c.pos - caver.pos;
        float d = length(to);
        if (d > stats.reach + c.radius) {
            continue;
        }
        float slack = std::atan2(c.radius, std::max(d, 1.0f));
        bool close = d < kCaverRadius + c.radius + 3.0f;
        float off = std::fabs(angleDiff(angle, angleOf(to)));
        if (!close && off > stats.arc * 0.5f + slack) {
            continue;
        }
        hurt(c, stats.damage, d > 0.01f ? to * (1.0f / d) : fromAngle(angle));
        ++hits;
    }
    cue(Sound::Swing, 0.0f, 1.0f, fx.range(0.92f, 1.08f));
    if (hits > 0) {
        float volume = std::min(1.0f, 0.6f + 0.15f * hits);
        cue(Sound::Hit, 0.0f, volume, fx.range(0.9f, 1.1f));
        shake = std::max(shake, 1.5f + 0.4f * std::min(hits, 5));
    }
}

// Returns the nearest creature within reach, or -1 if there's none.
int Game::nearestCreature(float reach) const {
    int best = -1;
    float bestGap = reach;
    for (size_t i = 0; i < creatures.size(); ++i) {
        const Creature& c = creatures[i];
        if (c.dead) {
            continue;
        }
        float gap = distance(c.pos, caver.pos) - c.radius;
        if (gap <= bestGap) {
            bestGap = gap;
            best = static_cast<int>(i);
        }
    }
    return best;
}

// Takes health off a creature and knocks it back.
void Game::hurt(Creature& c, float damage, Vec2 dir) {
    c.health -= damage;
    c.flash = 0.12f;
    float shove = c.kind == Kind::Bat ? 160.0f : (c.big ? 45.0f : 120.0f);
    c.knock += dir * shove;
    uint32_t ichor = c.kind == Kind::Bat ? 0x6a2c34u : 0xd8d0a0u;
    for (int i = 0; i < 3; ++i) {
        addIchor(c.pos, dir, ichor, 60.0f);
    }
    Flash f;
    f.pos = c.pos - dir * c.radius;
    f.life = 0.12f;
    f.radius = 18.0f;
    f.color = 0xffe0b0;
    flashes.push_back(f);
    if (c.health <= 0.0f) {
        kill(c);
    }
}

// Kills a creature, dropping its sparks.
void Game::kill(Creature& c) {
    if (c.dead) {
        return;
    }
    c.dead = true;
    if (c.kind == Kind::Bat) {
        ++tally.bats;
    } else if (c.big) {
        ++tally.elders;
    } else {
        ++tally.crawlers;
    }

    Spark s;
    s.pos = c.pos;
    s.vel = fx.direction() * fx.range(20.0f, 50.0f);
    s.value = c.big ? 5 : 1;
    sparks.push_back(s);

    uint32_t ichor = c.kind == Kind::Bat ? 0x6a2c34u : 0xd8d0a0u;
    int drops = c.big ? 16 : 8;
    for (int i = 0; i < drops; ++i) {
        addIchor(c.pos, fx.direction(), ichor, 45.0f);
    }
    Mark stain;
    stain.kind = MarkKind::Stain;
    stain.pos = c.pos;
    stain.angle = fx.range(0.0f, 2.0f * kPi);
    stain.life = 25.0f;
    stain.size = c.radius * 1.2f;
    stain.color = ichor;
    marks.push_back(stain);

    float pitch = fx.range(0.9f, 1.1f) * (c.big ? 0.7f : 1.0f);
    Sound sound = c.kind == Kind::Bat ? Sound::BatDie : Sound::CrawlerDie;
    cue(sound, panFor(c.pos), 1.0f, pitch);

    // Glowcaps grow where things die, more often when the caver needs one.
    float low = 1.0f - caver.health / stats.maxHealth;
    if (rng.chance(0.015f + 0.04f * low)) {
        glowcaps.push_back({c.pos + fx.direction() * 3.0f, 0.0f});
    }
}

// Burns creatures close to the lamp, once Hot Wick is taken.
void Game::scorch(float dt) {
    if (stats.burn <= 0.0f) {
        return;
    }
    float r = lightRadius() * 0.5f;
    bool any = false;
    for (Creature& c : creatures) {
        if (c.dead || distanceSq(c.pos, caver.pos) > r * r) {
            continue;
        }
        c.health -= stats.burn * dt;
        c.burning = 0.25f;
        any = true;
        if (fx.chance(dt * 6.0f)) {
            Particle ember;
            ember.kind = Bit::Ember;
            ember.pos = c.pos + fx.direction() * c.radius * 0.5f;
            ember.vel = fx.direction() * 6.0f;
            ember.rise = fx.range(12.0f, 24.0f);
            ember.life = fx.range(0.4f, 0.8f);
            ember.color = 0xff8a30;
            particles.push_back(ember);
        }
        if (c.health <= 0.0f) {
            kill(c);
        }
    }
    sizzleIn -= dt;
    if (any && sizzleIn <= 0.0f) {
        cue(Sound::Sizzle, 0.0f, 1.0f, fx.range(0.9f, 1.1f));
        sizzleIn = 0.35f;
    }
}

// Moves sparks, and gathers those that reach the caver.
void Game::moveSparks(float dt) {
    for (size_t i = 0; i < sparks.size();) {
        Spark& s = sparks[i];
        s.age += dt;
        Vec2 to = caver.pos - s.pos;
        float d = length(to);
        if (!s.homing && (d < stats.magnet || phase == Phase::Ending)) {
            s.homing = true;
        }
        if (s.homing) {
            s.pull += dt;
            float pace = 120.0f + 700.0f * s.pull;
            Vec2 want = to * (pace / std::max(d, 1.0f));
            s.vel = lerpv(s.vel, want, approach(9.0f, dt));
        } else {
            s.vel *= std::exp(-4.0f * dt);
        }
        Vec2 from = s.pos;
        s.pos += s.vel * dt;
        // Gather it if it touched the caver at any point on this step, so
        // a fast spark can't skip past.
        Vec2 path = s.pos - from;
        float along = clampf(dot(caver.pos - from, path) /
                                 std::max(lengthSq(path), 1e-6f),
                             0.0f, 1.0f);
        d = distance(caver.pos, from + path * along);
        if (d < kCaverRadius + 3.0f) {
            int value = s.value;
            swapRemove(sparks, i);
            gather(value);
            continue;
        }
        if (!s.homing && s.age > kSparkLife) {
            swapRemove(sparks, i);
            continue;
        }
        ++i;
    }
    comboTimer -= dt;
    if (comboTimer <= 0.0f) {
        combo = 0;
    }
}

// Adds gathered sparks to the count, and levels up when it's full.
void Game::gather(int value) {
    gathered += value;
    tally.sparks += value;
    if (sparkCues < 2) {
        int step = kChime[std::min(combo, kChimeSteps - 1)];
        cue(Sound::Spark, 0.0f, 1.0f, std::exp2(step / 12.0f));
        ++sparkCues;
    }
    combo = std::min(combo + 1, kChimeSteps - 1);
    comboTimer = 0.9f;
    while (gathered >= needed) {
        gathered -= needed;
        ++level;
        ++pendingLevels;
        needed = sparksToLevel(level);
    }
    tally.level = level;
}

// Picks up glowcaps the caver walks over.
void Game::moveGlowcaps(float dt) {
    for (size_t i = 0; i < glowcaps.size();) {
        Glowcap& g = glowcaps[i];
        g.age += dt;
        if (distance(g.pos, caver.pos) < kCaverRadius + 6.0f) {
            caver.health = std::min(stats.maxHealth, caver.health + 12.0f);
            cue(Sound::Heal);
            for (int k = 0; k < 12; ++k) {
                Particle t;
                t.kind = Bit::Twinkle;
                t.pos = g.pos + fx.direction() * fx.range(0.0f, 6.0f);
                t.vel = fx.direction() * fx.range(6.0f, 20.0f);
                t.rise = fx.range(10.0f, 30.0f);
                t.life = fx.range(0.5f, 1.0f);
                t.color = 0x7af0d8;
                particles.push_back(t);
            }
            swapRemove(glowcaps, i);
            continue;
        }
        if (g.age > kGlowcapLife) {
            swapRemove(glowcaps, i);
            continue;
        }
        ++i;
    }
}

// Removes dead creatures from the list.
void Game::clearDead() {
    for (size_t i = 0; i < creatures.size();) {
        if (creatures[i].dead) {
            swapRemove(creatures, i);
        } else {
            ++i;
        }
    }
}

// Ages and moves particles, marks, flashes and messages.
void Game::tickEffects(float dt) {
    size_t keep = 0;
    for (size_t i = 0; i < particles.size(); ++i) {
        Particle p = particles[i];
        p.age += dt;
        p.pos += p.vel * dt;
        if (p.kind == Bit::Ichor || p.kind == Bit::Drop) {
            p.rise -= 320.0f * dt;
            p.height += p.rise * dt;
            if (p.height <= 0.0f) {
                Mark m;
                m.pos = p.pos;
                if (p.kind == Bit::Drop) {
                    m.kind = MarkKind::Ripple;
                    m.life = 1.0f;
                    m.size = 1.0f;
                } else {
                    m.kind = MarkKind::Stain;
                    m.life = 12.0f;
                    m.size = 0.6f;
                    m.color = p.color;
                }
                marks.push_back(m);
                p.age = p.life;
            }
        } else if (p.kind == Bit::Dust) {
            p.vel *= std::exp(-3.0f * dt);
            p.size += dt * 4.0f;
        } else {
            p.height += p.rise * dt;
            p.vel *= std::exp(-3.0f * dt);
        }
        if (p.age < p.life) {
            particles[keep++] = p;
        }
    }
    particles.resize(keep);
    if (particles.size() > kMaxParticles) {
        size_t extra = particles.size() - kMaxParticles;
        particles.erase(particles.begin(),
                        particles.begin() + static_cast<ptrdiff_t>(extra));
    }

    keep = 0;
    for (size_t i = 0; i < marks.size(); ++i) {
        marks[i].age += dt;
        if (marks[i].age < marks[i].life) {
            marks[keep++] = marks[i];
        }
    }
    marks.resize(keep);
    if (marks.size() > kMaxMarks) {
        size_t extra = marks.size() - kMaxMarks;
        marks.erase(marks.begin(),
                    marks.begin() + static_cast<ptrdiff_t>(extra));
    }

    keep = 0;
    for (size_t i = 0; i < flashes.size(); ++i) {
        flashes[i].age += dt;
        if (flashes[i].age < flashes[i].life) {
            flashes[keep++] = flashes[i];
        }
    }
    flashes.resize(keep);

    for (Swing& s : swings) {
        s.age += dt;
    }
    shake *= std::exp(-9.0f * dt);
    hurtGlow = std::max(0.0f, hurtGlow - dt * 2.2f);
    flare = std::max(0.0f, flare - dt * 0.8f);
    bannerAge += dt;
    noteAge += dt;
    if (caver.shownHealth > caver.health) {
        caver.shownHealth = std::max(caver.health,
                                     caver.shownHealth - dt * 18.0f);
    } else {
        caver.shownHealth = caver.health;
    }
}

// Lets water drip in the dark now and then.
void Game::drip(float dt) {
    dripIn -= dt;
    if (dripIn > 0.0f) {
        return;
    }
    dripIn = fx.range(1.0f, 4.0f);
    Vec2 p = caver.pos + fx.direction() * fx.range(20.0f, 300.0f);
    if (!insideChamber(p, 6.0f) || inPillar(p, 2.0f)) {
        return;
    }
    Mark ripple;
    ripple.kind = MarkKind::Ripple;
    ripple.pos = p;
    ripple.life = 1.2f;
    ripple.size = 1.4f;
    marks.push_back(ripple);
    float d = distance(p, caver.pos);
    float volume = clampf(1.1f - d / 320.0f, 0.15f, 1.0f);
    cue(Sound::Drip, panFor(p), volume, fx.range(0.8f, 1.25f));
}

// Beats the caver's heart when health runs low.
void Game::heartbeat(float dt) {
    float share = caver.health / stats.maxHealth;
    if (share >= 0.3f) {
        beatIn = 0.0f;
        return;
    }
    beatIn -= dt;
    if (beatIn <= 0.0f) {
        beatIn = 0.55f + 1.2f * share;
        cue(Sound::Heartbeat);
    }
}

// Notices when the caver finds something on the floor.
void Game::explore() {
    for (size_t i = 0; i < remains.size(); ++i) {
        if (remainsSeen[i]) {
            continue;
        }
        const Decal& d = decals[static_cast<size_t>(remains[i])];
        if (distance(d.pos, caver.pos) < 24.0f) {
            remainsSeen[i] = true;
            announce("Someone else's lamp. Long cold.");
        }
    }
}

// Holds the run and shows three upgrades to choose from.
void Game::openChoice() {
    phase = Phase::Choosing;
    phaseTime = 0.0f;
    rollOffer();
    selected = 0;
    flare = 1.0f;
    cue(Sound::LevelUp);
}

// Picks three different upgrades to offer.
void Game::rollOffer() {
    offerCount = 0;
    for (int pick = 0; pick < 3; ++pick) {
        int total = 0;
        bool open[kUpCount] = {};
        for (int u = 0; u < kUpCount; ++u) {
            const UpInfo& info = upInfo(static_cast<Up>(u));
            bool offered = false;
            for (int k = 0; k < offerCount; ++k) {
                offered = offered || offer[k] == static_cast<Up>(u);
            }
            open[u] = info.weight > 0 && !offered &&
                      levels[u] < info.maxLevel;
            if (open[u]) {
                total += info.weight;
            }
        }
        if (total == 0) {
            break;
        }
        int roll = rng.between(0, total - 1);
        for (int u = 0; u < kUpCount; ++u) {
            if (!open[u]) {
                continue;
            }
            roll -= upInfo(static_cast<Up>(u)).weight;
            if (roll < 0) {
                offer[offerCount++] = static_cast<Up>(u);
                break;
            }
        }
    }
    // When the caver is badly hurt, one card is always a dressing.
    bool hurtBadly = caver.health < stats.maxHealth * 0.35f;
    if (offerCount < 3) {
        offer[offerCount++] = Up::Bandage;
    } else if (hurtBadly) {
        offer[2] = Up::Bandage;
    }
}

// Takes the upgrade on a card, if the cards are ready.
void Game::choose(int index) {
    if (index < 0 || index >= offerCount || phaseTime < kCardLock) {
        return;
    }
    Up up = offer[static_cast<size_t>(index)];
    if (up != Up::Bandage) {
        ++levels[static_cast<int>(up)];
    }
    stats = statsFor(levels);
    if (up == Up::StoutHeart) {
        caver.health += 10.0f;
    } else if (up == Up::Bandage) {
        caver.health += 20.0f;
    }
    caver.health = std::min(caver.health, stats.maxHealth);
    caver.shownHealth = std::min(caver.shownHealth, stats.maxHealth);
    cue(Sound::Choose);
    --pendingLevels;
    if (pendingLevels > 0) {
        phaseTime = 0.0f;
        rollOffer();
        selected = 0;
        cue(Sound::LevelUp);
    } else {
        phase = Phase::Playing;
        phaseTime = 0.0f;
        caver.hurt = std::max(caver.hurt, 0.5f);
    }
}

// Holds the run.
void Game::pause() {
    pausedFrom = phase;
    savedPhaseTime = phaseTime;
    phase = Phase::Paused;
    phaseTime = 0.0f;
    cue(Sound::Pause);
}

// Goes back to the run after a pause.
void Game::resume() {
    phase = pausedFrom;
    phaseTime = savedPhaseTime;
    cue(Sound::Pause, 0.0f, 1.0f, 1.3f);
}

// Holds the run if one is under way, as when the window loses focus.
void Game::pauseIfPlaying() {
    if (phase == Phase::Playing || phase == Phase::Choosing ||
        phase == Phase::Lighting) {
        pause();
    }
}

// Ends the run with the caver down and the lamp going out.
void Game::fall() {
    phase = Phase::Falling;
    phaseTime = 0.0f;
    tally.time = runTime;
    tally.won = false;
    tally.level = level;
    newBest = bestTime > 0.0f && runTime > bestTime;
    bestTime = std::max(bestTime, runTime);
    dropSpot = caver.pos + fromAngle(caver.facing) * 10.0f;
    keepInside(dropSpot, 3.0f);
    shake = 6.0f;
    cue(Sound::Fall);
}

// Ends the run with the caver still standing after ten minutes.
void Game::win() {
    phase = Phase::Ending;
    phaseTime = 0.0f;
    tally.time = kRunLength;
    tally.won = true;
    tally.level = level;
    newBest = bestTime > 0.0f && bestTime < kRunLength;
    bestTime = kRunLength;
    announce("The dark draws back");
    cue(Sound::Win);
}

// Moves on to the results.
void Game::showResults() {
    phase = Phase::Results;
    phaseTime = 0.0f;
    if (tally.won) {
        // Anything that hasn't fled yet is gone by now.
        creatures.clear();
    }
}

// Shows a message across the middle of the view.
void Game::announce(const char* text) {
    banner = text;
    bannerAge = 0.0f;
}

// Shows a short line of text near the bottom of the view.
void Game::toast(const char* text) {
    note = text;
    noteAge = 0.0f;
}

// Asks for a sound.
void Game::cue(Sound sound, float pan, float volume, float pitch) {
    cues.push_back({sound, pan, volume, pitch});
}

// Returns how far left or right a point is, for the sound's pan.
float Game::panFor(Vec2 p) const {
    return clampf((p.x - caver.pos.x) / 260.0f, -1.0f, 1.0f);
}

// Adds a drop of ichor flying from a creature.
void Game::addIchor(Vec2 p, Vec2 dir, uint32_t color, float speed) {
    Particle drop;
    drop.kind = Bit::Ichor;
    drop.pos = p;
    Vec2 scatter = fx.direction() * 0.6f;
    drop.vel = normalized(dir + scatter) * (speed * fx.range(0.5f, 1.3f));
    drop.height = 3.0f;
    drop.rise = fx.range(30.0f, 70.0f);
    drop.life = 2.0f;
    drop.size = fx.chance(0.3f) ? 2.0f : 1.0f;
    drop.color = color;
    particles.push_back(drop);
}

// Adds a puff of dust.
void Game::addDust(Vec2 p, float size) {
    Particle puff;
    puff.kind = Bit::Dust;
    puff.pos = p;
    puff.vel = fx.direction() * fx.range(3.0f, 10.0f);
    puff.life = fx.range(0.5f, 0.9f);
    puff.size = size;
    puff.color = 0x8a7c6c;
    particles.push_back(puff);
}

// Returns how far the light reaches, before flicker and phases.
float Game::baseLight() const {
    float u = clampf(runTime / kRunLength, 0.0f, 1.0f);
    return lerpf(kLightStart, kLightEnd, u) + stats.lampBonus;
}

// Returns how far the lamp's light reaches right now.
float Game::lightRadius() const {
    float u = clampf(runTime / kRunLength, 0.0f, 1.0f);
    float wobble = wander(clock * 7.0f, 11u) * 0.6f +
                   wander(clock * 19.0f, 23u) * 0.4f;
    // The flame gutters more as the oil runs low.
    float flicker = 1.0f + wobble * (0.012f + 0.035f * u) - 0.06f * hurtGlow;
    // While paused, the light stays as it was in the phase it came from.
    bool held = phase == Phase::Paused;
    Phase now = held ? pausedFrom : phase;
    float since = held ? savedPhaseTime : phaseTime;
    switch (now) {
    case Phase::Title:
        return kLightTitle * (1.0f + wobble * 0.05f);
    case Phase::Lighting: {
        float t = since / kLightingTime;
        return lerpf(kLightTitle, baseLight(), easeOutBack(t)) * flicker;
    }
    case Phase::Falling: {
        float t = clampf(since / 2.6f, 0.0f, 1.0f);
        return baseLight() * (1.0f - t) * (1.0f - t) * (1.0f + wobble * 0.3f);
    }
    case Phase::Ending:
        return (baseLight() + 90.0f * smoothstep(0.0f, 2.0f, since)) *
               flicker;
    case Phase::Results:
        return tally.won ? (baseLight() + 90.0f) * flicker : 0.0f;
    default:
        return (baseLight() + flare * 40.0f) * flicker;
    }
}

// Responds to a key or button being pressed.
void Game::press(Key key) {
    switch (phase) {
    case Phase::Title:
        if (key == Key::Back) {
            quit = true;
        } else {
            startRun();
        }
        break;
    case Phase::Lighting:
    case Phase::Playing:
        if (key == Key::Back || key == Key::Pause) {
            pause();
        }
        break;
    case Phase::Choosing:
        if (key == Key::Back || key == Key::Pause) {
            pause();
        } else if (key == Key::One) {
            choose(0);
        } else if (key == Key::Two) {
            choose(1);
        } else if (key == Key::Three) {
            choose(2);
        } else if (key == Key::Left && offerCount > 0) {
            selected = (selected + offerCount - 1) % offerCount;
            cue(Sound::Select);
        } else if (key == Key::Right && offerCount > 0) {
            selected = (selected + 1) % offerCount;
            cue(Sound::Select);
        } else if (key == Key::Confirm) {
            choose(selected);
        }
        break;
    case Phase::Paused:
        if (key == Key::Back) {
            quit = true;
        } else if (key == Key::Restart) {
            startRun();
        } else if (key == Key::Confirm || key == Key::Pause) {
            resume();
        }
        break;
    case Phase::Falling:
    case Phase::Ending:
        if (key == Key::Confirm && phaseTime > 1.0f) {
            showResults();
        }
        break;
    case Phase::Results:
        if (key == Key::Back) {
            quit = true;
        } else if ((key == Key::Confirm || key == Key::Restart) &&
                   phaseTime > 0.8f) {
            startRun();
        }
        break;
    }
}

// Responds to the mouse moving over, or clicking, a point in the view.
void Game::point(Vec2 at, bool click) {
    if (phase != Phase::Choosing) {
        if (click) {
            press(Key::Confirm);
        }
        return;
    }
    for (int i = 0; i < offerCount; ++i) {
        Box b = cardBox(i, offerCount);
        if (at.x >= b.x && at.x < b.x + b.w && at.y >= b.y &&
            at.y < b.y + b.h) {
            if (selected != i) {
                selected = i;
                cue(Sound::Select);
            }
            if (click) {
                choose(i);
            }
            return;
        }
    }
}
