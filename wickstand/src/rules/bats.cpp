// The Drip Bats: how they fly in from the dark to circle at the edge of the
// light, weaving in and out, how they take turns to hang still and swoop,
// how they flutter after a swoop and climb back, and what they do once the
// run is over. A bat flies over the stalagmites, the crawlers and the
// caver, and only the wall stops it.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "base/angles.h"
#include "base/easing.h"
#include "base/vec2.h"
#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// How far apart the points are at which a swoop's line is looked along for
// the wall, in pixels, and how many times the stretch that meets it is
// halved, which finds the wall's edge to well within a hundredth of a
// pixel.
constexpr float kProbeGap = 1.0f;
constexpr int32_t kHalvings = 12;

// How many times a circling bat is drawn back to the circle's most from
// the caver and pushed back inside the wall, at most, should either carry
// it past the other. Only where the wall bends hard does it take more than
// once.
constexpr int32_t kSettles = 3;

// The stretch of distances from the caver's middle at which the bats
// circle, for the light as it reaches now.
struct Circle {
    float nearEdge = 0.0f;  // its edge nearest the caver
    float farEdge = 0.0f;   // its edge farthest from the caver
    float most = 0.0f;      // the farthest from the caver a bat circles
};

// Returns the bats' circle for the light as it reaches now: circleNearest
// to circleFarthest past its edge, but never farther than circleMost.
Circle circleOf(const World& world, const Tuning& tuning) {
    const float reach = world.lamp.reach;
    Circle circle;
    circle.nearEdge =
        std::min(reach + tuning.circleNearest, tuning.circleMost);
    circle.farEdge =
        std::min(reach + tuning.circleFarthest, tuning.circleMost);
    circle.most = tuning.circleMost;
    return circle;
}

// Returns how far a bat of a size can fly from a point along a way, a way
// one long, up to a length, before it would first be inside the wall: the
// whole length if it never would.
float clearRun(const Chamber& chamber, Vec2 from, Vec2 way, float most,
               float size) {
    if (most <= 0.0f) {
        return 0.0f;
    }
    // Along a straight line, the point farthest from the chamber's middle
    // is one of its ends, and a body no farther out than the wall's nearest
    // reach, less its size, is clear of the wall whichever way it is.
    const Wall& wall = chamber.wall;
    const float clearOut =
        *std::min_element(wall.reach.begin(), wall.reach.end()) - size;
    if (std::max(length(from), length(from + way * most)) <= clearOut) {
        return most;
    }
    const auto probes = static_cast<int32_t>(std::ceil(most / kProbeGap));
    float clear = 0.0f;
    for (int32_t probe = 1; probe <= probes; ++probe) {
        const float along =
            std::min(most, kProbeGap * static_cast<float>(probe));
        if (!inWall(chamber, from + way * along, size)) {
            clear = along;
            continue;
        }
        float blocked = along;
        for (int32_t halving = 0; halving < kHalvings; ++halving) {
            const float middle = (clear + blocked) / 2.0f;
            if (inWall(chamber, from + way * middle, size)) {
                blocked = middle;
            } else {
                clear = middle;
            }
        }
        return clear;
    }
    return most;
}

// Returns where a circling bat at a point is kept to: no farther from the
// caver than the circle's most, so that it's carried along by a caver who
// walks away from it, and inside the wall, which wins if the two disagree.
Vec2 settled(const Chamber& chamber, Vec2 caver, Vec2 pos, float most,
             float size) {
    for (int32_t settle = 0; settle < kSettles; ++settle) {
        if (distanceSq(pos, caver) > most * most) {
            pos = caver + wayFrom(caver, pos) * most;
        }
        const Vec2 inside = insideWall(chamber, pos, size);
        if (inside == pos) {
            break;
        }
        pos = inside;
    }
    return pos;
}

// Flies an arriving bat straight in toward the caver at its speed, or
// straight out from it if it's nearer than its circle, until it reaches
// its circle. It's circling from then on, with the wait for its turn drawn.
void arrive(Bat& bat, Vec2 caver, const Tuning& tuning, const Circle& circle,
            Rng& play) {
    const float away = distance(bat.pos, caver);
    const Vec2 out = wayFrom(caver, bat.pos);
    const float flight = bat.speed * kStepSeconds;
    float to = away;
    bool reached = true;
    if (away > circle.farEdge) {
        to = std::max(circle.farEdge, away - flight);
        reached = to <= circle.farEdge;
    } else if (away < circle.nearEdge) {
        to = std::min(circle.nearEdge, away + flight);
        reached = to >= circle.nearEdge;
    }
    const Vec2 next = caver + out * to;
    bat.vel = (next - bat.pos) * static_cast<float>(kStepsPerSecond);
    bat.pos = next;
    if (reached) {
        bat.move = BatMove::Circling;
        bat.turnIn = stepsIn(
            play.range(tuning.circlingShortest, tuning.circlingLongest));
    }
}

// Flies a circling bat round the caver at its speed, the way it circles,
// at a distance that weaves in and out across its circle once every
// weaveSeconds, closing on that distance at its speed when it moves faster
// than the bat can fly. While the run goes on, its wait counts down.
void circleRound(Bat& bat, Vec2 caver, const Tuning& tuning,
                 const Circle& circle, bool playing) {
    const float away = distance(bat.pos, caver);
    const Vec2 out = wayFrom(caver, bat.pos);
    const float flight = bat.speed * kStepSeconds;
    const float middle = (circle.nearEdge + circle.farEdge) / 2.0f;
    const float half = (circle.farEdge - circle.nearEdge) / 2.0f;
    const float weaving = middle + half * sine(bat.weave);
    const float to = away + clampf(weaving - away, -flight, flight);
    // It flies its speed's worth round, on the circle of its new distance.
    const Vec2 sideways = perp(out) * (bat.round * flight);
    const Vec2 way = normalized(out * to + sideways);
    const Vec2 next = caver + (way == Vec2{} ? out : way) * to;
    bat.vel = (next - bat.pos) * static_cast<float>(kStepsPerSecond);
    bat.pos = next;
    if (tuning.weaveSeconds > 0.0f) {
        bat.weave += kTau * kStepSeconds / tuning.weaveSeconds;
        if (bat.weave >= kTau) {
            bat.weave -= kTau;
        }
    }
    if (playing) {
        --bat.turnIn;
    }
}

// Begins a bat's swoop from where it hangs: a straight line through the
// caver's middle as it stands now, and on swoopPast beyond it, ending
// sooner only where the bat would first be inside the wall. The swoop is
// reported, and the bat flies from the next step on.
void beginSwoop(Bat& bat, Vec2 caver, const Chamber& chamber,
                const Tuning& tuning, std::vector<Event>& events) {
    const Vec2 from = bat.pos;
    const Vec2 way = wayFrom(from, caver);
    const float whole = distance(from, caver) + tuning.swoopPast;
    const float run = clearRun(chamber, from, way, whole, tuning.batSize);
    bat.move = BatMove::Swoop;
    bat.swoopEnd = from + way * run;
    bat.vel = way * bat.swoopSpeed;
    Event swoop;
    swoop.kind = EventKind::BatSwoop;
    swoop.id = bat.id;
    swoop.creature = CreatureKind::DripBat;
    swoop.at = from;
    swoop.angle = angleOf(way);
    swoop.reach = run;
    events.push_back(swoop);
}

// Flies a swooping bat straight on toward the end of its swoop at its swoop
// speed, whatever the caver does, and makes it spent once it's there,
// fluttering on the way it swooped.
void swoopOn(Bat& bat, const Tuning& tuning) {
    const Vec2 to = bat.swoopEnd - bat.pos;
    const float left = length(to);
    if (left > bat.swoopSpeed * kStepSeconds) {
        bat.vel = to * (bat.swoopSpeed / left);
        bat.pos += bat.vel * kStepSeconds;
        return;
    }
    Vec2 way = normalized(bat.vel);
    if (way == Vec2{}) {
        way = normalized(to);
    }
    bat.pos = bat.swoopEnd;
    spendBat(bat, way, tuning);
}

// Flutters a spent bat on at spentSpeed the way it was going, and counts
// down its flutter. In the step that leaves none, it's arriving, to climb
// back to the edge of the light.
void flutter(Bat& bat, const Tuning& tuning) {
    bat.vel = normalized(bat.vel) * tuning.spentSpeed;
    bat.pos += bat.vel * kStepSeconds;
    --bat.left;
    if (bat.left <= 0) {
        bat.move = BatMove::Arriving;
    }
}

// Flies a bat straight away from the caver at fleeShare of its speed.
void flee(Bat& bat, Vec2 caver, const Tuning& tuning) {
    bat.vel = wayFrom(caver, bat.pos) * (bat.speed * tuning.fleeShare);
    bat.pos += bat.vel * kStepSeconds;
}

// Moves one bat by what it's doing, or away from the caver once the run is
// won, then by its shove, which dies away, and keeps it inside the wall and
// a circling bat within the circle's most of the caver. A bat in its tell
// hangs still, and in the step its tell runs out, its swoop begins.
void moveBat(Bat& bat, World& world, const Tuning& tuning,
             const Circle& circle, bool won, bool playing, Rng& play,
             std::vector<Event>& events) {
    const Vec2 caver = world.caver.pos;
    if (won) {
        flee(bat, caver, tuning);
    } else {
        switch (bat.move) {
        case BatMove::Arriving:
            arrive(bat, caver, tuning, circle, play);
            break;
        case BatMove::Circling:
            circleRound(bat, caver, tuning, circle, playing);
            break;
        case BatMove::Tell:
            --bat.left;
            if (bat.left <= 0) {
                beginSwoop(bat, caver, world.chamber, tuning, events);
            }
            return;
        case BatMove::Swoop:
            swoopOn(bat, tuning);
            break;
        case BatMove::Spent:
            flutter(bat, tuning);
            break;
        }
    }
    bat.pos += bat.knock * kStepSeconds;
    bat.knock *= decay(tuning.knockFade, kStepSeconds);
    if (!won && bat.move == BatMove::Circling) {
        bat.pos = settled(world.chamber, caver, bat.pos, circle.most,
                          tuning.batSize);
    } else {
        bat.pos = insideWall(world.chamber, bat.pos, tuning.batSize);
    }
}

// Says whether one bat takes the next turn before another: one whose mate
// has died first, then the one whose wait ran out longest ago, then the
// one with the lower id.
bool goesBefore(const Bat& a, const Bat& b) {
    if (a.next != b.next) {
        return a.next;
    }
    if (a.turnIn != b.turnIn) {
        return a.turnIn < b.turnIn;
    }
    return a.id < b.id;
}

// Gives the next turn, if no bat is taking one, to a circling bat whose
// wait is over or whose mate has died since its last turn. It hangs still
// at once, for tellSeconds, and its tell is reported.
void giveTurn(World& world, const Tuning& tuning,
              std::vector<Event>& events) {
    Bat* chosen = nullptr;
    for (Bat& bat : world.bats) {
        if (takingTurn(bat)) {
            return;
        }
        const bool due = bat.move == BatMove::Circling &&
                         (bat.turnIn <= 0 || bat.next);
        if (due && (!chosen || goesBefore(bat, *chosen))) {
            chosen = &bat;
        }
    }
    if (!chosen) {
        return;
    }
    // It stops in the air, where its turn found it.
    chosen->move = BatMove::Tell;
    chosen->left = stepsIn(tuning.tellSeconds);
    chosen->vel = Vec2{};
    chosen->knock = Vec2{};
    chosen->next = false;
    Event tell;
    tell.kind = EventKind::BatTell;
    tell.id = chosen->id;
    tell.creature = CreatureKind::DripBat;
    tell.at = chosen->pos;
    events.push_back(tell);
}

} // namespace

// Moves the Drip Bats, each by what it was doing as the step began, and
// gives the next turn while the run goes on. Once the caver has fallen,
// they circle overhead, and once the run is won, they flee and are gone.
void moveBats(World& world, const Tuning& tuning, Rng& play,
              std::vector<Event>& events) {
    const bool won = isWon(world, tuning);
    const bool fallen = !won && hasFallen(world);
    const bool playing = !won && !fallen;
    const Circle circle = circleOf(world, tuning);
    for (Bat& bat : world.bats) {
        // Outside play no bat takes a turn or flutters: each circles
        // overhead or flees, and one arriving flies on to its circle.
        if (!playing && bat.move != BatMove::Arriving) {
            bat.move = BatMove::Circling;
        }
        moveBat(bat, world, tuning, circle, won, playing, play, events);
    }
    if (won) {
        const Vec2 caver = world.caver.pos;
        const float gone = world.lamp.reach + tuning.goneBeyond;
        // Says whether a bat has fled far enough into the dark to go.
        auto fled = [&](const Bat& bat) {
            return distanceSq(bat.pos, caver) > gone * gone;
        };
        std::erase_if(world.bats, fled);
    }
    if (playing) {
        giveTurn(world, tuning, events);
    }
}
