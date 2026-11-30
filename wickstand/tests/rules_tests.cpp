// Tests of the rules' front: a run made from a seed, its stages, its fixed
// steps, its record and its fingerprint.
#include <doctest/doctest.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "rules/run.h"

namespace {

// Steps a run a number of times, steered the same way each time.
void stepRun(Run& run, int32_t steps, Steer steer = Steer{}) {
    for (int32_t i = 0; i < steps; ++i) {
        run.step(steer);
    }
}

// Returns how many steps a record holds, adding up its rows of steps.
int64_t stepsIn(const Record& record) {
    int64_t steps = 0;
    for (const Call& call : record.calls) {
        if (call.kind == CallKind::Step) {
            steps += call.count;
        }
    }
    return steps;
}

// Returns a row of identical steps, as a record holds it.
Call steps(int8_t x, int8_t y, int32_t count) {
    Call call;
    call.x = x;
    call.y = y;
    call.count = count;
    return call;
}

// Makes a run that's walked about in the dark a while, lit along the way.
Run wanderingRun(uint64_t seed) {
    Run run(seed);
    stepRun(run, 90);
    run.light();
    for (int32_t turn = 0; turn < 40; ++turn) {
        Steer steer{(turn * 37) % 201 - 100, (turn * 53) % 201 - 100};
        stepRun(run, 1 + turn % 7, steer);
    }
    stepRun(run, 400, Steer{0, -100});
    return run;
}

} // namespace

TEST_CASE("A run waits on the title, its clock stopped, until it's lit") {
    Run run(5);
    CHECK(run.phase() == Phase::Title);
    stepRun(run, 600);
    CHECK(run.phase() == Phase::Title);
    CHECK(run.world().clock == 0);
    CHECK(run.takeEvents().empty());
}

TEST_CASE("\"The flame flares up over 1.1 seconds ... and the clock "
          "starts.\"") {
    Run run(5);
    run.light();
    CHECK(run.phase() == Phase::Lighting);
    stepRun(run, 131);
    CHECK(run.phase() == Phase::Lighting);
    CHECK(run.world().clock == 0);
    stepRun(run, 1);
    CHECK(run.phase() == Phase::Playing);
    CHECK(run.world().clock == 0);
    // Then it runs at 120 steps to the second.
    stepRun(run, kStepsPerSecond);
    CHECK(run.world().clock == kStepsPerSecond);
    CHECK(run.phaseSteps() == kStepsPerSecond);
}

TEST_CASE("Lighting the lamp is reported once, and only from the title") {
    Run run(5);
    run.light();
    std::vector<Event> events = run.takeEvents();
    REQUIRE(events.size() == 1u);
    CHECK(events[0].kind == EventKind::Lit);
    CHECK(run.takeEvents().empty());
    run.light();
    stepRun(run, 10);
    run.light();
    CHECK(run.takeEvents().empty());
    CHECK(run.phase() == Phase::Lighting);
}

TEST_CASE("\"At 10:00 the dark draws back, and the run is won.\"") {
    // Nothing comes out of the dark, not crawlers, rings or bats, so the
    // caver can stand still for ten minutes.
    Tuning quiet;
    quiet.crawlerRate = 0.0f;
    quiet.crawlerRateGrowth = 0.0f;
    quiet.crawlerRateCurve = 0.0f;
    quiet.ringCrawlers.fill(0);
    quiet.mostBats.fill(0);
    Run run(5, quiet);
    run.light();
    stepRun(run, 132);
    REQUIRE(run.phase() == Phase::Playing);
    run.takeEvents();
    stepRun(run, 10 * 60 * kStepsPerSecond - 1);
    CHECK(run.phase() == Phase::Playing);
    CHECK(run.takeEvents().empty());
    stepRun(run, 1);
    CHECK(run.phase() == Phase::Won);
    CHECK(run.world().clock == 10 * 60 * kStepsPerSecond);
    std::vector<Event> events = run.takeEvents();
    REQUIRE(events.size() == 1u);
    CHECK(events[0].kind == EventKind::Win);
    // The clock stops at 10:00.
    stepRun(run, 600);
    CHECK(run.world().clock == 10 * 60 * kStepsPerSecond);
}

TEST_CASE("The numbers come from the tuning, so changed copies can be "
          "tried") {
    Tuning quick;
    quick.lightingSeconds = 0.5f;
    quick.runSeconds = 2.0f;
    Run run(5, quick);
    run.light();
    stepRun(run, 60);
    CHECK(run.phase() == Phase::Playing);
    stepRun(run, 2 * kStepsPerSecond);
    CHECK(run.phase() == Phase::Won);
}

TEST_CASE("A record holds the version, the seed and every call, in order") {
    Run run(77);
    stepRun(run, 10);
    run.light();
    stepRun(run, 5, Steer{100, 0});
    stepRun(run, 3, Steer{100, 0});
    stepRun(run, 2, Steer{-100, 50});
    run.light();
    stepRun(run, 1);
    const Record& record = run.record();
    CHECK(record.version == kGameVersion);
    CHECK(record.seed == uint64_t{77});
    std::vector<Call> calls{steps(0, 0, 10), Call{CallKind::Light},
                            steps(100, 0, 8), steps(-100, 50, 2),
                            Call{CallKind::Light}, steps(0, 0, 1)};
    CHECK(record.calls == calls);
    CHECK(stepsIn(record) == 21);
}

TEST_CASE("Steering is kept within -100 to 100, as the record shows") {
    Run run(3);
    run.step(Steer{250, -999});
    run.step(Steer{-101, 101});
    std::vector<Call> calls{steps(100, -100, 1), steps(-100, 100, 1)};
    CHECK(run.record().calls == calls);
}

TEST_CASE("The same seed and calls make the same run, step by step") {
    Run a(1234);
    Run b(1234);
    a.light();
    b.light();
    for (int32_t i = 0; i < 2000; ++i) {
        Steer steer{(i * 7) % 201 - 100, (i * 13) % 201 - 100};
        a.step(steer);
        b.step(steer);
        REQUIRE(a.fingerprint() == b.fingerprint());
    }
    CHECK(a.record() == b.record());
}

TEST_CASE("A run's fingerprint changes as the run moves on") {
    Run run(9);
    uint64_t title = run.fingerprint();
    run.light();
    uint64_t lit = run.fingerprint();
    run.step(Steer{});
    uint64_t stepped = run.fingerprint();
    CHECK(title != lit);
    CHECK(lit != stepped);
    CHECK(title != stepped);
}

TEST_CASE("Replaying a record makes the same run again") {
    Run run = wanderingRun(2026);
    std::optional<Run> again = replay(run.record());
    REQUIRE(again.has_value());
    CHECK(again->fingerprint() == run.fingerprint());
    CHECK(again->record() == run.record());
    CHECK(again->phase() == run.phase());
    CHECK(again->world().clock == run.world().clock);
}

TEST_CASE("A record from another version of the game doesn't replay") {
    Record record = wanderingRun(2026).record();
    record.version = "0.0.9";
    CHECK_FALSE(replay(record).has_value());
}

TEST_CASE("A record written as text reads back the same") {
    Record record = wanderingRun(18446744073709551557ull).record();
    std::optional<Record> read = readRecord(writeRecord(record));
    REQUIRE(read.has_value());
    CHECK(*read == record);
}

TEST_CASE("A record's text holds a line for each call") {
    Run run(42);
    stepRun(run, 300);
    run.light();
    stepRun(run, 45, Steer{100, 0});
    CHECK(writeRecord(run.record()) ==
          "wickstand record\n"
          "version " + std::string(kGameVersion) + "\n"
          "seed 42\n"
          "step 0 0 300\n"
          "light\n"
          "step 100 0 45\n");
}

TEST_CASE("Text that isn't a whole, sound record isn't read as one") {
    const std::string good = "wickstand record\nversion 0.1.0\nseed 7\n";
    CHECK(readRecord(good).has_value());
    CHECK(readRecord(good + "\r\nstep 1 -2 3\r\n\r\nlight\r\n").has_value());
    const char* bad[] = {
        "",
        "a shopping list\nversion 0.1.0\nseed 7\n",
        "wickstand record\nseed 7\n",
        "wickstand record\nversion 0.1.0\n",
        "wickstand record\nversion 0.1.0\nseed seven\n",
        "wickstand record\nversion 0.1.0\nseed -7\n",
    };
    for (const char* text : bad) {
        CAPTURE(text);
        CHECK_FALSE(readRecord(text).has_value());
    }
    const char* badLines[] = {
        "step 101 0 1",   "step 0 -101 1", "step 0 0 0",
        "step 0 0",       "step 0 0 1 9",  "step a b c",
        "light up",       "swing 1",       "step 0 0 99999999999",
    };
    for (const char* line : badLines) {
        CAPTURE(line);
        CHECK_FALSE(readRecord(good + line + "\n").has_value());
    }
}
