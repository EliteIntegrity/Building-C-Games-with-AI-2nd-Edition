// The run: the rules' front, and the only class the other parts use. It's
// made from a seed, advances in fixed steps of 1/120 second, and keeps a
// record of every call made on it, so it can be made again exactly.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "base/rng.h"
#include "rules/events.h"
#include "rules/record.h"
#include "rules/tuning.h"
#include "rules/world.h"

// How many fixed steps the rules take for each second of a run.
inline constexpr int32_t kStepsPerSecond = 120;

// The length of one fixed step, in seconds.
inline constexpr float kStepSeconds = 1.0f / kStepsPerSecond;

// The stages a run goes through, from the title to its end.
enum class Phase : uint8_t {
    Title,     // the chamber on the title, with the lamp turned low
    Lighting,  // the lamp flaring up, before the clock starts
    Playing,   // the ten minutes
    Falling,   // the caver down, and the lamp going out
    Won,       // the ten minutes held, and the dark drawing back
    Over,      // the lamp out after a fall
};

// The way the caver is told to walk: whole numbers from -100 to 100 across
// and down, so that a record holds exactly what the rules were given.
struct Steer {
    int32_t x = 0;
    int32_t y = 0;
};

// One run, from the title to its end. Its stages go Title, Lighting and
// Playing, then Falling and Over after a fall, or Won after ten minutes.
// Each step sets the lamp's reach by lampReach in rules/systems.h, and:
// - on the title, nothing else happens;
// - while the lamp is lit, the caver walks, and the clock waits;
// - while playing, playStep runs, which sets out its own order, and its
//   Fall or Win moves the run to Falling or Won;
// - while falling, and once it's over, the crawlers close in and wait, the
//   bats circle overhead, and Falling becomes Over when the lamp is out,
//   lampOutSeconds after the fall;
// - once won, the caver walks, the crawlers and the bats flee, and the
//   sparks fly in.
// Nothing comes out of the dark, nothing is hurt, and no bat takes a turn,
// outside play. Outside play, moveCrawlers and moveBats run in that order,
// and moveBats reports nothing.
class Run {
public:
    // Makes a run from a seed, on the title with its lamp not yet lit. Its
    // world is startingWorld's, in a chamber laid out afresh from the seed
    // by layChamber in rules/systems.h, drawing from the layout stream
    // alone. So the same seed always lays out the same chamber, and the
    // title shows it.
    explicit Run(uint64_t seed, const Tuning& tuning = Tuning{});

    // Lights the lamp, which begins the run if it's still on the title.
    void light();

    // Advances the run by one fixed step, with the caver steered by steer,
    // which is kept within -100 to 100. While an offer waits, the run is
    // held, and a step changes nothing but the record.
    void step(Steer steer);

    // Returns the three upgrades waiting to be chosen, from the left card
    // to the right, or nothing if no offer waits.
    std::optional<Offer> offer() const;

    // Takes the card at a place in the waiting offer: 0 for the left card,
    // 1 for the middle and 2 for the right. If more levels are owed, the
    // next offer follows at once; if not, the run goes on. With no offer
    // waiting, or a place that isn't 0, 1 or 2, it changes nothing but the
    // record, which notes every call.
    void choose(int32_t place);

    // The dev screen's commands follow, for finding a bug rather than for
    // play. Each acts only while the run is being played and no offer
    // waits, and otherwise changes nothing but the record, which notes
    // every call, so that a replay makes each one again.

    // Sets the caver's health, kept within 0 and its most. At 0, the caver
    // falls in the next step, unless that step reaches the run's end: a
    // step of play looks for the win first, so the run is won instead,
    // with the caver still at 0.
    void setHealth(int32_t health);

    // Gives the caver a level of an upgrade, as taking its card would, so
    // that Stout Heart also raises its most health and heals it, and Field
    // Dressing heals it, but it pays for no level and makes the caver no
    // safer. It gives nothing past an upgrade's most levels, or for a
    // number that isn't an upgrade's.
    void giveUpgrade(Upgrade upgrade);

    // Skips the clock ahead to a time on it, in whole seconds, such as 150
    // for the first ring at 2:30. The clock is set a step short of the
    // time, so that the next step of play is the one in which it reaches
    // it, and whatever comes then comes, while nothing due in the time
    // skipped does. The lamp's reach is set afresh for the new time. A time
    // the clock has passed, or reaches in its next step anyway, skips
    // nothing, and one past the run's length skips to its end.
    void skipTo(int32_t seconds);

    // Returns the stage the run has reached.
    Phase phase() const { return phase_; }

    // Returns how many steps the run has spent in its stage so far.
    int32_t phaseSteps() const { return phaseSteps_; }

    // Returns the world, to read how things are.
    const World& world() const { return world_; }

    // Hands over what has happened since the last call, and forgets it.
    std::vector<Event> takeEvents();

    // Returns the record of every call made on the run so far.
    const Record& record() const { return record_; }

    // Returns a hash of the run as it stands, so that two runs can be
    // compared and a mismatch shows where they parted. It takes in the
    // run's stage and the whole world, field by field: its chamber, its
    // bats, each crawler's wait and the schedule of the pairs among it.
    uint64_t fingerprint() const;

private:
    // Moves the run into a new stage.
    void enter(Phase phase);

    // Adds a call to the record, folding a step into the row before it
    // when the steering is the same.
    void note(const Call& call);

    Tuning tuning_;
    World world_;
    Record record_;
    std::vector<Event> events_;
    Phase phase_ = Phase::Title;
    int32_t phaseSteps_ = 0;
    Rng layout_;  // lays out the chamber
    Rng play_;    // decides everything that happens in play
    Rng drips_;   // decides where and when water drips
    // A hash of the chamber's wall and stalagmites, which never change once
    // it's laid out, taken then, so that each fingerprint takes them in
    // without hashing them all again.
    uint64_t layoutHash_ = 0;
};

// Makes a run again from its record by making the same calls in order, or
// gives nothing if the record comes from another version of the game.
std::optional<Run> replay(const Record& record,
                          const Tuning& tuning = Tuning{});
