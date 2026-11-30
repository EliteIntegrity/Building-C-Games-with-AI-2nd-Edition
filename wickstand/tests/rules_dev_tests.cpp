// Tests of the dev screen's commands on the run, for finding a bug rather
// than for play: setting the caver's health, giving it any upgrade and
// skipping the clock ahead to a time. Each is a call on the run, so the
// record keeps it and a replay makes it again, and each acts only in play,
// while no offer waits. The last test replays the golden run that skips
// ahead to the first ring.
#include <doctest/doctest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "rules_worlds.h"

namespace {

// Steps a run a number of times, steered the same way each time.
void stepRun(Run& run, int32_t steps, Steer steer = Steer{}) {
    for (int32_t i = 0; i < steps; ++i) {
        run.step(steer);
    }
}

// Returns a run whose lamp has been lit and has flared up, so that its
// clock has started, played for a number of steps more with the caver
// standing still.
Run playing(const Tuning& tuning, int32_t steps, uint64_t seed = 14) {
    Run run(seed, tuning);
    run.light();
    stepRun(run, stepsFor(tuning.lightingSeconds));
    REQUIRE(run.phase() == Phase::Playing);
    stepRun(run, steps);
    return run;
}

// Returns one of the dev screen's calls, as a record holds it.
Call devCall(CallKind kind, int32_t value) {
    Call call;
    call.kind = kind;
    call.value = value;
    return call;
}

// Returns the last call in a run's record. If there's none, it stops the
// test, rather than the whole test program.
Call lastCall(const Run& run) {
    const std::vector<Call>& calls = run.record().calls;
    REQUIRE_FALSE(calls.empty());
    return calls.back();
}

// Returns the levels taken of one upgrade in a run.
int32_t levelsOf(const Run& run, Upgrade upgrade) {
    return run.world().upgrades[static_cast<size_t>(upgrade)];
}

// Returns the design's numbers with only the rings coming out of the dark:
// no crawlers at their steady rate, and no Drip Bats. So nothing is felled
// and no offer comes, and the clock runs on unheld.
Tuning onlyRings() {
    Tuning tuning = nothingComes();
    tuning.ringCrawlers = Tuning{}.ringCrawlers;
    return tuning;
}

// Returns how many crawlers are still waiting in a ring.
int32_t waitingInRing(const World& world) {
    int32_t waiting = 0;
    for (const Crawler& crawler : world.crawlers) {
        waiting += crawler.wait > 0 ? 1 : 0;
    }
    return waiting;
}

// Returns the design's numbers with every spark a new level, crawlers
// coming quickly and a caver hard to fell, so that an offer comes early.
Tuning quickOffers() {
    Tuning tuning;
    tuning.levelSparks = 1.0f;
    tuning.levelSparksGrowth = 0.0f;
    tuning.levelSparksCurve = 0.0f;
    tuning.crawlerRate = 4.0f;
    tuning.caverHealth = 1000.0f;
    return tuning;
}

} // namespace

TEST_CASE("setHealth sets the caver's health, kept within 0 and its most, "
          "and the record keeps each call as it was made") {
    Run run = playing(nothingComes(), 60);
    run.setHealth(20);
    CHECK(run.world().caver.health == 20.0f);
    CHECK(lastCall(run) == devCall(CallKind::Health, 20));
    run.setHealth(999);
    CHECK(run.world().caver.health == 50.0f);
    CHECK(lastCall(run) == devCall(CallKind::Health, 999));
    run.setHealth(-7);
    CHECK(run.world().caver.health == 0.0f);
    CHECK(lastCall(run) == devCall(CallKind::Health, -7));
    // It makes the caver no safer, and changes nothing else about it.
    CHECK(run.world().caver.safe == 0);
    CHECK(run.world().caver.maxHealth == 50.0f);
}

TEST_CASE("At 0 health, the caver falls in the next step, and once it has "
          "fallen, setHealth can't bring it back") {
    Run run = playing(nothingComes(), 60);
    run.takeEvents();
    run.setHealth(0);
    CHECK(run.phase() == Phase::Playing);
    CHECK(run.takeEvents().empty());
    run.step(Steer{});
    CHECK(run.phase() == Phase::Falling);
    CHECK(kindsOf(run.takeEvents()) == "Fall");
    run.setHealth(50);
    CHECK(run.world().caver.health == 0.0f);
    CHECK(lastCall(run) == devCall(CallKind::Health, 50));
}

TEST_CASE("At 0 health, the caver wins rather than falls when the next "
          "step reaches the run's end, since a step looks for the win "
          "first") {
    Run run = playing(nothingComes(), 60);
    run.skipTo(600);
    run.setHealth(0);
    run.takeEvents();
    run.step(Steer{});
    CHECK(run.world().clock == clockAt(10, 0));
    CHECK(run.phase() == Phase::Won);
    CHECK(kindsOf(run.takeEvents()) == "Win");
    CHECK(run.world().caver.health == 0.0f);
    // The run stays won, and the caver never falls.
    stepRun(run, kStepsPerSecond);
    CHECK(run.phase() == Phase::Won);
    CHECK(only(run.takeEvents(), EventKind::Fall).empty());
}

TEST_CASE("giveUpgrade raises an upgrade a level, as its card would, but "
          "pays for no level and makes the caver no safer") {
    Run run = playing(nothingComes(), 60);
    run.giveUpgrade(Upgrade::hot_wick);
    CHECK(levelsOf(run, Upgrade::hot_wick) == 1);
    CHECK(lastCall(run) == devCall(CallKind::Give, 8));
    const World& world = run.world();
    CHECK(world.level.number == 1);
    CHECK(world.level.owed == 0);
    CHECK(world.level.sparks == 0);
    CHECK_FALSE(run.offer().has_value());
    CHECK(world.caver.safe == 0);
    // The upgrade works from the next step on, as one taken from a card
    // does: Hot Wick's level makes Hot Wick's burn.
    CHECK(statsFor(world, Tuning{}).burn == 5.0f);
}

TEST_CASE("A Stout Heart given raises the most health and heals, and a "
          "Field Dressing given heals, never above the most") {
    Run run = playing(nothingComes(), 60);
    run.setHealth(30);
    run.giveUpgrade(Upgrade::stout_heart);
    // "Stout Heart: Your health can go 10 higher, and you heal 10 now."
    CHECK(run.world().caver.maxHealth == 60.0f);
    CHECK(run.world().caver.health == 40.0f);
    // "Field Dressing: You heal 20 now."
    run.giveUpgrade(Upgrade::field_dressing);
    CHECK(run.world().caver.health == 60.0f);
    run.giveUpgrade(Upgrade::field_dressing);
    CHECK(run.world().caver.health == 60.0f);
    CHECK(levelsOf(run, Upgrade::field_dressing) == 2);
    // The most health that Stout Heart raised is what setHealth keeps to.
    run.setHealth(100);
    CHECK(run.world().caver.health == 60.0f);
}

TEST_CASE("giveUpgrade gives nothing past an upgrade's most levels, or for "
          "a number that isn't an upgrade's") {
    Run run = playing(nothingComes(), 60);
    run.giveUpgrade(Upgrade::backswing);
    run.giveUpgrade(Upgrade::backswing);
    CHECK(levelsOf(run, Upgrade::backswing) == 1);
    for (int32_t i = 0; i < 7; ++i) {
        run.giveUpgrade(Upgrade::quick_hands);
    }
    CHECK(levelsOf(run, Upgrade::quick_hands) == 5);
    const uint64_t before = run.fingerprint();
    run.giveUpgrade(static_cast<Upgrade>(kUpgradeCount));
    run.giveUpgrade(static_cast<Upgrade>(255));
    CHECK(run.fingerprint() == before);
    // The record keeps every call, even those that gave nothing.
    const std::vector<Call>& calls = run.record().calls;
    REQUIRE(calls.size() >= 11u);
    CHECK(calls[calls.size() - 11] == devCall(CallKind::Give, 9));
    CHECK(calls[calls.size() - 2] == devCall(CallKind::Give, kUpgradeCount));
    CHECK(calls.back() == devCall(CallKind::Give, 255));
}

TEST_CASE("skipTo sets the clock a step short of a time, so that the step "
          "that reaches it is played, and the first ring comes at 2:30") {
    Run run = playing(onlyRings(), 600);
    run.takeEvents();
    run.skipTo(150);
    CHECK(run.world().clock == clockAt(2, 30) - 1);
    CHECK(lastCall(run) == devCall(CallKind::Skip, 150));
    CHECK(run.takeEvents().empty());
    CHECK(waitingInRing(run.world()) == 0);
    run.step(Steer{});
    CHECK(run.world().clock == clockAt(2, 30));
    std::vector<Event> rings = only(run.takeEvents(), EventKind::Ring);
    REQUIRE(rings.size() == 1u);
    CHECK(rings[0].count == 1);
    // "At 2:30 ... crawlers come out all around you at once, just beyond
    // the light: 10 of them".
    CHECK(waitingInRing(run.world()) == 10);
}

TEST_CASE("After a skip, the lamp's reach is the one for the new time") {
    Run run = playing(nothingComes(), 60);
    run.skipTo(300);
    // "Its reach starts at 150 pixels and falls steadily to 48 at 10:00."
    const float share = static_cast<float>(clockAt(5, 0) - 1) /
                        static_cast<float>(clockAt(10, 0));
    CHECK(run.world().lamp.reach ==
          doctest::Approx(150.0f - 102.0f * share).epsilon(0.0001));
}

TEST_CASE("Nothing due in the time skipped comes, as the rings at 2:30 and "
          "5:00 don't when the clock skips past them") {
    Run run = playing(onlyRings(), 600);
    run.skipTo(301);
    run.takeEvents();
    stepRun(run, 2 * kStepsPerSecond);
    CHECK(only(run.takeEvents(), EventKind::Ring).empty());
    CHECK(run.world().clock == clockAt(5, 3) - 1);
}

TEST_CASE("A skip never goes back, and one past ten minutes skips to the "
          "run's end") {
    Run run = playing(nothingComes(), 0);
    run.skipTo(60);
    CHECK(run.world().clock == clockAt(1, 0) - 1);
    // A time that has passed, or that the next step reaches anyway, skips
    // nothing.
    for (int32_t seconds : {30, 60, -5, 0}) {
        CAPTURE(seconds);
        run.skipTo(seconds);
        CHECK(run.world().clock == clockAt(1, 0) - 1);
    }
    run.step(Steer{});
    run.skipTo(60);
    CHECK(run.world().clock == clockAt(1, 0));
    run.skipTo(100000);
    CHECK(run.world().clock == clockAt(10, 0) - 1);
    run.takeEvents();
    run.step(Steer{});
    CHECK(run.phase() == Phase::Won);
    CHECK(kindsOf(run.takeEvents()) == "Win");
}

TEST_CASE("Outside play, or while an offer waits, the dev screen's commands "
          "change nothing but the record") {
    // Calls each command once, and checks that the run is as it was, while
    // its record holds the three calls.
    auto tryAll = [](Run& run) {
        const uint64_t before = run.fingerprint();
        const size_t calls = run.record().calls.size();
        run.setHealth(10);
        run.giveUpgrade(Upgrade::stout_heart);
        run.skipTo(150);
        CHECK(run.fingerprint() == before);
        const std::vector<Call>& now = run.record().calls;
        REQUIRE(now.size() == calls + 3);
        CHECK(now[calls] == devCall(CallKind::Health, 10));
        CHECK(now[calls + 1] == devCall(CallKind::Give, 6));
        CHECK(now[calls + 2] == devCall(CallKind::Skip, 150));
    };

    SUBCASE("On the title") {
        Run run(14);
        stepRun(run, 60);
        tryAll(run);
    }
    SUBCASE("While the lamp flares up") {
        Run run(14);
        run.light();
        stepRun(run, 60);
        REQUIRE(run.phase() == Phase::Lighting);
        tryAll(run);
    }
    SUBCASE("While an offer waits") {
        Run run = playing(quickOffers(), 0);
        for (int32_t step = 0; step < 60 * kStepsPerSecond && !run.offer();
             ++step) {
            run.step(Steer{});
        }
        REQUIRE(run.offer().has_value());
        tryAll(run);
    }
    SUBCASE("Once the run is won") {
        Tuning quick = nothingComes();
        quick.runSeconds = 2.0f;
        Run run = playing(quick, 2 * kStepsPerSecond);
        REQUIRE(run.phase() == Phase::Won);
        tryAll(run);
    }
}

TEST_CASE("A record's text holds the dev screen's calls, one to a line, and "
          "reads back the same") {
    Run run(42);
    run.light();
    stepRun(run, 132);
    run.setHealth(12);
    run.giveUpgrade(Upgrade::hot_wick);
    run.skipTo(150);
    stepRun(run, 2, Steer{100, 0});
    const std::string text = writeRecord(run.record());
    CHECK(text == "wickstand record\n"
                  "version " + std::string(kGameVersion) + "\n"
                  "seed 42\n"
                  "light\n"
                  "step 0 0 132\n"
                  "health 12\n"
                  "give 8\n"
                  "skip 150\n"
                  "step 100 0 2\n");
    std::optional<Record> read = readRecord(text);
    REQUIRE(read.has_value());
    CHECK(*read == run.record());
}

TEST_CASE("A dev screen's call in a record's text is its word and one whole "
          "number, and a give's is an upgrade's number") {
    const std::string good = "wickstand record\nversion 0.1.0\nseed 7\n";
    struct Line {
        const char* text;  // the line as a record holds it
        Call call;         // the call it reads as
    };
    const Line lines[] = {
        {"health 30", devCall(CallKind::Health, 30)},
        {"health -4", devCall(CallKind::Health, -4)},
        {"give 0", devCall(CallKind::Give, 0)},
        {"give 11", devCall(CallKind::Give, 11)},
        {"give 255", devCall(CallKind::Give, 255)},
        {"skip 150", devCall(CallKind::Skip, 150)},
        {"skip -1", devCall(CallKind::Skip, -1)},
    };
    for (const Line& line : lines) {
        CAPTURE(std::string(line.text));
        std::optional<Record> read = readRecord(good + line.text + "\n");
        REQUIRE(read.has_value());
        REQUIRE(read->calls.size() == 1u);
        CHECK(read->calls[0] == line.call);
    }
    const char* badLines[] = {
        "health",     "health thirty", "health 3 0",       "give",
        "give -1",    "give 256",      "give hot_wick",    "skip",
        "skip 2:30",  "skip 1 2",      "health 9999999999",
    };
    for (const char* line : badLines) {
        CAPTURE(std::string(line));
        CHECK_FALSE(readRecord(good + line + "\n").has_value());
    }
}

TEST_CASE("Replaying a record makes the dev screen's calls again") {
    Run run = playing(Tuning{}, 300, 2026);
    run.setHealth(25);
    run.giveUpgrade(Upgrade::bright_lamp);
    run.giveUpgrade(Upgrade::stout_heart);
    run.skipTo(150);
    stepRun(run, 600, Steer{0, 100});
    std::optional<Run> again = replay(run.record());
    REQUIRE(again.has_value());
    CHECK(again->fingerprint() == run.fingerprint());
    CHECK(again->record() == run.record());
    CHECK(again->world().clock == run.world().clock);
    CHECK(again->world().caver.maxHealth == 60.0f);
}

TEST_CASE("The golden run skip_to_the_first_ring skips ahead to 2:30, and "
          "the first ring comes") {
    const std::filesystem::path path =
        std::filesystem::path(__FILE__).parent_path() / "records" /
        "skip_to_the_first_ring.txt";
    std::ifstream file(path, std::ios::binary);
    const std::string unread = path.string() + " can't be read";
    REQUIRE_MESSAGE(file.good(), unread);
    std::ostringstream text;
    text << file.rdbuf();
    std::optional<Record> record = readRecord(text.str());
    REQUIRE(record.has_value());
    bool skips = false;
    for (const Call& call : record->calls) {
        skips = skips || call == devCall(CallKind::Skip, 150);
    }
    CHECK(skips);
    std::optional<Run> run = replay(*record);
    REQUIRE(run.has_value());
    // A replay keeps every event, since none has been taken from it.
    std::vector<Event> rings = only(run->takeEvents(), EventKind::Ring);
    REQUIRE(rings.size() == 1u);
    CHECK(rings[0].count == 1);
    CHECK(run->world().clock > clockAt(2, 30));
}
