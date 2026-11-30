// Tests of a record's tally, from tools/tally.h, which the replay tool
// prints with --tally: what a record's run did, measured as Chapter 28
// measured John's runs, checked here against the golden run of a caver
// who stands still, replayed afresh a step at a time, and against the
// tally's own sums and words. It runs in-process, so it runs on every
// build, in Node too.
#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "rules/record.h"
#include "rules/run.h"
#include "tally.h"

namespace {

// Returns a golden run from tests/records, where the golden runs are kept,
// by its name.
Record golden(const char* name) {
    const std::filesystem::path path =
        std::filesystem::path(__FILE__).parent_path() / "records" /
        (std::string(name) + ".txt");
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    std::optional<Record> record = readRecord(text.str());
    REQUIRE(record.has_value());
    return *record;
}

// Returns the golden run of a caver who stands still.
Record standStill() { return golden("stand_still"); }

// What a record's run did, counted here a step at a time by the
// definitions the tally gives, apart from the tally's own code.
struct Counted {
    std::array<float, 3> damage{};
    int32_t swoops = 0;          // begun on steps taken in play
    int32_t swoopsAfter = 0;     // begun on steps taken after play ended
    int32_t batHits = 0;
    int32_t fellAt = -1;         // the clock as the caver fell, if it did
    int32_t clock = 0;
    int32_t felled = 0;
    int32_t level = 0;
};

// Replays a record a call at a time, counting as the tally should.
Counted countOf(const Record& record) {
    Counted counted;
    Run run(record.seed);
    for (const Call& call : record.calls) {
        switch (call.kind) {
        case CallKind::Light:
            run.light();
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
        case CallKind::Step:
            for (int32_t i = 0; i < call.count; ++i) {
                const bool playing = run.phase() == Phase::Playing;
                run.step(Steer{call.x, call.y});
                for (const Event& event : run.takeEvents()) {
                    if (event.kind == EventKind::CaverHurt) {
                        counted.damage[static_cast<size_t>(
                            event.creature)] += event.amount;
                        counted.batHits +=
                            event.creature == CreatureKind::DripBat ? 1 : 0;
                    } else if (event.kind == EventKind::BatSwoop) {
                        ++(playing ? counted.swoops : counted.swoopsAfter);
                    } else if (event.kind == EventKind::Fall) {
                        counted.fellAt = run.world().clock;
                    }
                }
            }
            break;
        }
        run.takeEvents();
    }
    const World& world = run.world();
    counted.clock = world.clock;
    counted.felled = world.tally.paleCrawlers + world.tally.elderCrawlers +
                     world.tally.dripBats;
    counted.level = world.level.number;
    return counted;
}

// Says whether a text holds some words.
bool holds(const std::string& text, const std::string& words) {
    return text.find(words) != std::string::npos;
}

} // namespace

TEST_CASE("A record's tally measures its run: the damage each kind dealt, "
          "the swoops in play and those that hit, the creatures felled, and "
          "when it ended") {
    const Record record = standStill();
    const Counted counted = countOf(record);
    const RecordTally tally = tallyOf(record);
    CHECK(tally.seed == record.seed);
    for (size_t kind = 0; kind < counted.damage.size(); ++kind) {
        CAPTURE(kind);
        CHECK(tally.damage[kind] == counted.damage[kind]);
    }
    // Standing still, the caver is bitten and swooped on, and falls.
    CHECK(counted.damage[0] > 0.0f);
    CHECK(counted.batHits > 0);
    REQUIRE(counted.fellAt > 0);
    CHECK(tally.ending == RunEnd::Fell);
    CHECK(tally.clock == counted.fellAt);
    CHECK(tally.clock == counted.clock);
    // Only the swoops begun while the run was played count, not those of
    // the bats still circling over the fallen caver.
    CHECK(tally.swoops == counted.swoops);
    CHECK(tally.swoopsHit == counted.batHits);
    CHECK(tally.swoopsHit <= tally.swoops);
    // Each swoop ended one way: it hit, it missed, it crossed a caver
    // nothing could hurt, or the fall cut it short.
    CHECK(swoopsMissed(tally) >= 0);
    CHECK(tally.swoopsHit + swoopsMissed(tally) + tally.swoopsSafe +
              tally.swoopsCut ==
          tally.swoops);
    CHECK(swoopsMissed(tally) > 0);
    CHECK(tally.played == tally.clock);
    CHECK_FALSE(helped(tally));
    CHECK(tally.felled == counted.felled);
    CHECK(tally.level == counted.level);
}

TEST_CASE("A record's tally reads as words, with each share, each rate a "
          "minute, and how the swoops ended") {
    RecordTally tally;
    tally.seed = 7;
    tally.ending = RunEnd::Fell;
    tally.clock = (9 * 60 + 33) * kStepsPerSecond;
    tally.played = tally.clock;
    tally.level = 22;
    tally.damage = {300.0f, 23.6f, 39.2f};
    tally.swoops = 273;
    tally.swoopsHit = 6;
    tally.swoopsSafe = 1;
    tally.swoopsCut = 1;
    tally.felled = 1911;
    const std::string text = tallyText({tally});
    CAPTURE(text);
    CHECK(holds(text, "seed 7: fell at 9:33, level 22"));
    CHECK(holds(text, "damage 362.8 in 9:33 played, 38.0 a minute"));
    CHECK(holds(text, "drip bats 39.2 (10.8%)"));
    CHECK(holds(text, "swoops 273: 6 hit, 265 missed, 1 over a safe caver, "
                      "1 cut short, 2.2% hit"));
    CHECK(holds(text, "felled 1911, 200.1 a minute"));
    CHECK_FALSE(holds(text, "dev screen"));
}

TEST_CASE("Several records' tally adds them up, as the bats' aim is "
          "measured from a person's runs together") {
    RecordTally won;
    won.seed = 1;
    won.ending = RunEnd::Won;
    won.clock = 600 * kStepsPerSecond;
    won.played = won.clock;
    won.level = 24;
    won.damage = {10.0f, 10.0f, 30.0f};
    won.swoops = 100;
    won.swoopsHit = 5;
    won.felled = 1200;
    RecordTally fell = won;
    fell.seed = 2;
    fell.ending = RunEnd::Fell;
    fell.clock = 300 * kStepsPerSecond;
    fell.played = fell.clock;
    fell.level = 20;
    fell.damage = {40.0f, 0.0f, 10.0f};
    fell.felled = 300;
    const std::string text = tallyText({won, fell});
    CAPTURE(text);
    CHECK(holds(text, "seed 1: won at 10:00, level 24"));
    CHECK(holds(text, "seed 2: fell at 5:00, level 20"));
    CHECK(holds(text, "all 2: 1 won, 1 fell, 0 still going, 0 never lit, "
                      "level 22.0 on average"));
    CHECK(holds(text, "damage 100.0 in 15:00 played, 6.7 a minute"));
    CHECK(holds(text, "drip bats 40.0 (40.0%)"));
    CHECK(holds(text, "swoops 200: 10 hit, 190 missed, 0 over a safe "
                      "caver, 0 cut short, 5.0% hit"));
    CHECK(holds(text, "felled 1500, 100.0 a minute"));
}

TEST_CASE("A record's tally takes its rates by the time played, never by a "
          "skip's jump, and says the dev screen helped it") {
    const RecordTally tally = tallyOf(golden("skip_to_the_first_ring"));
    // The skip jumps the clock to the first ring, at 2:30, and the record
    // plays on for a few seconds more.
    CHECK(tally.clock >= 150 * kStepsPerSecond);
    CHECK(tally.played > 0);
    CHECK(tally.played < 20 * kStepsPerSecond);
    CHECK(tally.skips == 1);
    CHECK(helped(tally));
    const std::string text = tallyText({tally});
    CAPTURE(text);
    CHECK(holds(text, ", helped by the dev screen: 1 skip\n"));
    CHECK(holds(text, " in 0:"));
    const std::string both = tallyText({tally, tallyOf(standStill())});
    CHECK(holds(both, ", 1 helped by the dev screen, "));
}

TEST_CASE("Several records' tally counts a record never lit apart from "
          "those still going") {
    const RecordTally title = tallyOf(golden("wait_on_the_title"));
    REQUIRE(title.ending == RunEnd::NotLit);
    const std::string text = tallyText({title, tallyOf(standStill())});
    CAPTURE(text);
    CHECK(holds(text, "all 2: 0 won, 1 fell, 0 still going, 1 never lit, "));
}

TEST_CASE("A swoop still under way as a record ends is cut short, not "
          "missed, and one that crosses a caver nothing can hurt is counted "
          "apart") {
    // The golden run that walks in circles ends during a swoop.
    const RecordTally circles = tallyOf(golden("walk_in_circles"));
    CHECK(circles.ending == RunEnd::StillGoing);
    CHECK(circles.swoopsCut == 1);
    CHECK(circles.swoopsHit + swoopsMissed(circles) + circles.swoopsSafe +
              circles.swoopsCut ==
          circles.swoops);
    // The one that wanders has a swoop cross it while it's safe, just
    // bitten, which did no harm but wasn't dodged.
    const RecordTally wander = tallyOf(golden("wander"));
    CHECK(wander.swoopsSafe == 1);
    CHECK(wander.swoopsHit + swoopsMissed(wander) + wander.swoopsSafe +
              wander.swoopsCut ==
          wander.swoops);
}

TEST_CASE("A swoop begun once the run isn't being played counts for "
          "nothing, as over a fallen caver") {
    const Tuning tuning;
    Run run(3, tuning);
    Event swoop;
    swoop.kind = EventKind::BatSwoop;
    swoop.id = 40;
    swoop.creature = CreatureKind::DripBat;
    RecordTally tally;
    std::vector<SwoopUnderWay> swoops;
    tallyStep(tally, swoops, {swoop}, run.world(), tuning, false);
    CHECK(tally.swoops == 0);
    CHECK(swoops.empty());
    tallyStep(tally, swoops, {swoop}, run.world(), tuning, true);
    CHECK(tally.swoops == 1);
    // No bat 40 swoops in that world, so the swoop ends at once, and it
    // missed.
    CHECK(swoops.empty());
    CHECK(swoopsMissed(tally) == 1);
}
