// The run: its stages, its fixed steps, the dev screen's commands, its
// record and its fingerprint.
#include "rules/run.h"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>

#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// The streams the run draws from, each a sequence of its own from the seed.
constexpr uint64_t kLayoutStream = 1;
constexpr uint64_t kPlayStream = 2;
constexpr uint64_t kDripStream = 3;

// Keeps one part of the steering within -100 to 100.
int8_t clampSteer(int32_t v) {
    return static_cast<int8_t>(v < -100 ? -100 : (v > 100 ? 100 : v));
}

// Says whether the dev screen's commands act on a run now, which they do
// only while it's being played and no offer waits.
bool takesDevCalls(const Run& run) {
    return run.phase() == Phase::Playing && !run.offer().has_value();
}

// Returns one of the dev screen's calls, with the number it was given.
Call devCall(CallKind kind, int32_t value) {
    Call call;
    call.kind = kind;
    call.value = value;
    return call;
}

// Builds a hash one field at a time, by the FNV-1a recipe, so that a
// fingerprint never takes in the leftover bytes in the gaps of a struct.
class Hasher {
public:
    // Adds a 32-bit number to the hash, a byte at a time.
    void add(uint32_t v) {
        for (int shift = 0; shift < 32; shift += 8) {
            hash_ ^= (v >> shift) & 0xffu;
            hash_ *= 0x100000001b3ull;
        }
    }

    // Adds a whole number to the hash.
    void add(int32_t v) { add(static_cast<uint32_t>(v)); }

    // Adds a fraction to the hash, by its bits.
    void add(float v) { add(std::bit_cast<uint32_t>(v)); }

    // Adds a vector to the hash, across and then down.
    void add(Vec2 v) {
        add(v.x);
        add(v.y);
    }

    // Adds a yes or no to the hash.
    void add(bool v) { add(v ? 1u : 0u); }

    // Adds how many things a list holds to the hash.
    void add(size_t count) { add(static_cast<uint32_t>(count)); }

    // Returns the hash of everything added so far.
    uint64_t value() const { return hash_; }

private:
    uint64_t hash_ = 0xcbf29ce484222325ull;
};

// Returns a hash of the parts of a chamber that never change once it's
// laid out: its wall all the way round, and its stalagmites.
uint64_t hashLayout(const Chamber& chamber) {
    Hasher hasher;
    for (float reach : chamber.wall.reach) {
        hasher.add(reach);
    }
    hasher.add(chamber.stalagmites.size());
    for (const Stalagmite& stalagmite : chamber.stalagmites) {
        hasher.add(stalagmite.pos);
        hasher.add(stalagmite.size);
    }
    return hasher.value();
}

// Adds the whole world to a hash, field by field, with the hash of its
// chamber's layout standing for the wall and the stalagmites.
void hashWorld(Hasher& hasher, const World& world, uint64_t layout) {
    hasher.add(world.clock);
    // The layout's hash, its low half first.
    hasher.add(static_cast<uint32_t>(layout));
    hasher.add(static_cast<uint32_t>(layout >> 32));
    hasher.add(world.chamber.lostCavers.size());
    for (const LostCaver& lost : world.chamber.lostCavers) {
        hasher.add(lost.pos);
        hasher.add(lost.oilTaken);
    }
    const Caver& caver = world.caver;
    hasher.add(caver.pos);
    hasher.add(caver.vel);
    hasher.add(caver.knock);
    hasher.add(caver.facing);
    hasher.add(caver.health);
    hasher.add(caver.maxHealth);
    hasher.add(caver.safe);
    hasher.add(world.pick.readyIn);
    hasher.add(world.pick.backswingIn);
    hasher.add(world.pick.backswingAngle);
    hasher.add(world.crawlers.size());
    for (const Crawler& crawler : world.crawlers) {
        hasher.add(crawler.id);
        hasher.add(static_cast<uint32_t>(crawler.kind));
        hasher.add(crawler.pos);
        hasher.add(crawler.vel);
        hasher.add(crawler.knock);
        hasher.add(crawler.health);
        hasher.add(crawler.speed);
        hasher.add(crawler.damage);
        hasher.add(crawler.wait);
    }
    hasher.add(world.bats.size());
    for (const Bat& bat : world.bats) {
        hasher.add(bat.id);
        hasher.add(bat.mate);
        hasher.add(static_cast<uint32_t>(bat.move));
        hasher.add(bat.pos);
        hasher.add(bat.vel);
        hasher.add(bat.knock);
        hasher.add(bat.health);
        hasher.add(bat.speed);
        hasher.add(bat.swoopSpeed);
        hasher.add(bat.damage);
        hasher.add(bat.round);
        hasher.add(bat.weave);
        hasher.add(bat.left);
        hasher.add(bat.turnIn);
        hasher.add(bat.next);
        hasher.add(bat.swoopEnd);
    }
    hasher.add(world.sparks.size());
    for (const Spark& spark : world.sparks) {
        hasher.add(spark.pos);
        hasher.add(spark.vel);
        hasher.add(spark.worth);
        hasher.add(spark.age);
        hasher.add(spark.flying);
    }
    hasher.add(world.lamp.reach);
    hasher.add(world.lamp.flare);
    hasher.add(world.lamp.dip);
    const Level& level = world.level;
    hasher.add(level.number);
    hasher.add(level.sparks);
    hasher.add(level.needed);
    hasher.add(level.owed);
    hasher.add(level.offer.has_value());
    if (level.offer) {
        for (Upgrade upgrade : *level.offer) {
            hasher.add(static_cast<uint32_t>(upgrade));
        }
    }
    for (int32_t taken : world.upgrades) {
        hasher.add(taken);
    }
    hasher.add(world.tally.paleCrawlers);
    hasher.add(world.tally.elderCrawlers);
    hasher.add(world.tally.dripBats);
    hasher.add(world.tally.sparks);
    hasher.add(world.nextId);
    hasher.add(world.crawlersDue);
    hasher.add(world.pairDue);
    hasher.add(world.pairs);
}

} // namespace

// Makes a run from a seed, on the title with its lamp not yet lit, in a
// chamber laid out from the seed's layout stream.
Run::Run(uint64_t seed, const Tuning& tuning)
    : tuning_(tuning), world_(startingWorld(tuning)),
      layout_(seed, kLayoutStream), play_(seed, kPlayStream),
      drips_(seed, kDripStream) {
    world_.chamber = layChamber(tuning_, layout_);
    layoutHash_ = hashLayout(world_.chamber);
    record_.seed = seed;
}

// Lights the lamp, which begins the run if it's still on the title.
void Run::light() {
    note(Call{CallKind::Light});
    if (phase_ == Phase::Title) {
        enter(Phase::Lighting);
        Event lit;
        lit.kind = EventKind::Lit;
        lit.at = world_.caver.pos;
        events_.push_back(lit);
    }
}

// Advances the run by one fixed step, with the caver steered by steer.
void Run::step(Steer steer) {
    Call call;
    call.x = clampSteer(steer.x);
    call.y = clampSteer(steer.y);
    note(call);
    if (world_.level.offer) {
        // The run is held until a card is chosen.
        return;
    }
    const Steer kept{call.x, call.y};
    ++phaseSteps_;
    switch (phase_) {
    case Phase::Title:
        break;
    case Phase::Lighting:
        walkCaver(world_, tuning_, kept);
        if (phaseSteps_ >= stepsIn(tuning_.lightingSeconds)) {
            enter(Phase::Playing);
        }
        break;
    case Phase::Playing:
        playStep(world_, tuning_, play_, kept, events_);
        if (isWon(world_, tuning_)) {
            enter(Phase::Won);
        } else if (hasFallen(world_)) {
            enter(Phase::Falling);
        } else {
            // A step of play sets the lamp's reach itself.
            return;
        }
        break;
    case Phase::Falling:
        // The crawlers close in and wait, and the bats circle overhead.
        moveCrawlers(world_, tuning_);
        moveBats(world_, tuning_, play_, events_);
        if (phaseSteps_ >= stepsIn(tuning_.lampOutSeconds)) {
            enter(Phase::Over);
        }
        break;
    case Phase::Over:
        moveCrawlers(world_, tuning_);
        moveBats(world_, tuning_, play_, events_);
        break;
    case Phase::Won:
        // The crawlers and the bats flee, and the sparks fly in.
        walkCaver(world_, tuning_, kept);
        moveCrawlers(world_, tuning_);
        moveBats(world_, tuning_, play_, events_);
        moveSparks(world_, tuning_, events_);
        break;
    }
    world_.lamp.reach = lampReach(world_, tuning_, phase_, phaseSteps_);
}

// Returns the three upgrades waiting to be chosen, if any are.
std::optional<Offer> Run::offer() const { return world_.level.offer; }

// Takes the card at a place in the waiting offer, noting the call either
// way.
void Run::choose(int32_t place) {
    Call call;
    call.kind = CallKind::Choose;
    call.place = place;
    note(call);
    takeCard(world_, tuning_, play_, place);
}

// Sets the caver's health, kept within 0 and its most, in play alone.
void Run::setHealth(int32_t health) {
    note(devCall(CallKind::Health, health));
    if (!takesDevCalls(*this)) {
        return;
    }
    Caver& caver = world_.caver;
    caver.health =
        std::min(std::max(static_cast<float>(health), 0.0f), caver.maxHealth);
}

// Gives the caver a level of an upgrade, as its card would, in play alone.
void Run::giveUpgrade(Upgrade upgrade) {
    note(devCall(CallKind::Give, static_cast<int32_t>(upgrade)));
    const auto index = static_cast<size_t>(upgrade);
    if (!takesDevCalls(*this) || index >= world_.upgrades.size()) {
        return;
    }
    const int32_t most = tuning_.mostLevels[index];
    if (most > 0 && world_.upgrades[index] >= most) {
        return;
    }
    raiseUpgrade(world_, tuning_, upgrade);
}

// Skips the clock ahead to a step short of a time, in play alone, and sets
// the lamp's reach for it.
void Run::skipTo(int32_t seconds) {
    note(devCall(CallKind::Skip, seconds));
    if (!takesDevCalls(*this)) {
        return;
    }
    const int64_t end = stepsIn(tuning_.runSeconds);
    const int64_t time = std::min(int64_t{seconds} * kStepsPerSecond, end);
    if (time - 1 <= world_.clock) {
        return;
    }
    world_.clock = static_cast<int32_t>(time - 1);
    // A step of play sets the reach the creatures meet in the next one, by
    // the clock as it stands at its end.
    world_.lamp.reach = lampReach(world_, tuning_, Phase::Playing, 0);
}

// Hands over what has happened since the last call, and forgets it.
std::vector<Event> Run::takeEvents() {
    std::vector<Event> taken;
    taken.swap(events_);
    return taken;
}

// Returns a hash of the run as it stands: its stage, the whole world, its
// chamber, its bats and the schedule of the pairs among it, and where its
// play stream has got to.
uint64_t Run::fingerprint() const {
    Hasher hasher;
    hasher.add(static_cast<uint32_t>(phase_));
    hasher.add(phaseSteps_);
    hashWorld(hasher, world_, layoutHash_);
    Rng peek = play_;
    hasher.add(peek.next());
    return hasher.value();
}

// Moves the run into a new stage.
void Run::enter(Phase phase) {
    phase_ = phase;
    phaseSteps_ = 0;
}

// Adds a call to the record, folding a step into the row before it when
// the steering is the same.
void Run::note(const Call& call) {
    std::vector<Call>& calls = record_.calls;
    if (call.kind == CallKind::Step && !calls.empty()) {
        Call& last = calls.back();
        if (last.kind == CallKind::Step && last.x == call.x &&
            last.y == call.y &&
            last.count < std::numeric_limits<int32_t>::max()) {
            ++last.count;
            return;
        }
    }
    calls.push_back(call);
}

// Makes a run again from its record by making the same calls in order.
std::optional<Run> replay(const Record& record, const Tuning& tuning) {
    if (record.version != kGameVersion) {
        return std::nullopt;
    }
    Run run(record.seed, tuning);
    for (const Call& call : record.calls) {
        switch (call.kind) {
        case CallKind::Light:
            run.light();
            break;
        case CallKind::Step:
            for (int32_t i = 0; i < call.count; ++i) {
                run.step(Steer{call.x, call.y});
            }
            break;
        case CallKind::Choose:
            run.choose(call.place);
            break;
        case CallKind::Health:
            run.setHealth(call.value);
            break;
        case CallKind::Give:
            run.giveUpgrade(static_cast<Upgrade>(call.value));
            break;
        case CallKind::Skip:
            run.skipTo(call.value);
            break;
        }
    }
    return run;
}
