// Tests of a step of play, in the order playStep sets out, where two things
// meet in one step, and of whole runs: the run held for a card, the record
// with its choices, the fall and the win.
#include <doctest/doctest.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "rules_worlds.h"

namespace {

// Returns steering that wanders, turning every three quarters of a second.
Steer wandering(int32_t step) {
    int32_t turn = step / 90;
    return Steer{(turn * 37) % 201 - 100, (turn * 53) % 201 - 100};
}

// Steps a run a number of times, steered the same way each time.
void stepRun(Run& run, int32_t steps, Steer steer = Steer{}) {
    for (int32_t i = 0; i < steps; ++i) {
        run.step(steer);
    }
}

// Lights a run, and steps it until play begins.
void startPlaying(Run& run) {
    run.light();
    stepRun(run, stepsFor(1.1f));
}

// Returns the design's numbers with every spark a new level, crawlers
// coming quickly and a caver hard to fell, so that offers come early.
Tuning quickLevels() {
    Tuning tuning;
    tuning.levelSparks = 1.0f;
    tuning.levelSparksGrowth = 0.0f;
    tuning.levelSparksCurve = 0.0f;
    tuning.crawlerRate = 4.0f;
    tuning.caverHealth = 1000.0f;
    return tuning;
}

// Steps a run standing still until an offer waits, for at most a minute,
// and says whether one came.
bool stepUntilOffered(Run& run) {
    for (int32_t i = 0; i < 60 * kStepsPerSecond && !run.offer(); ++i) {
        run.step(Steer{});
    }
    return run.offer().has_value();
}

// Steps a run a number of times, standing still, and takes the left card
// whenever an offer waits, so that no level holds it.
void playOn(Run& run, int32_t steps) {
    for (int32_t i = 0; i < steps; ++i) {
        while (run.offer()) {
            run.choose(0);
        }
        run.step(Steer{});
    }
}

// Returns how many crawlers have ever come out in a run, from the next id.
int32_t crawlersSoFar(const Run& run) { return run.world().nextId - 1; }

} // namespace

TEST_CASE("A step of play goes in order: bites, then the pick, then the "
          "sparks and the level they bring") {
    Tuning tuning = noCrawlers();
    World world = playingWorld(tuning);
    world.level.sparks = 4;
    // A crawler pressing into the caver, which it bites and the pick then
    // kills, and a spark lying on the caver, which brings a level.
    int32_t biter = addCrawler(world, tuning, Vec2{10.0f, 0.0f}).id;
    addSpark(world, Vec2{0.0f, -2.0f});
    Rng play(5, 2);
    std::vector<Event> events;
    playStep(world, tuning, play, Steer{}, events);
    CHECK(kindsOf(events) == "CaverHurt Swing CreatureHurt CreatureKilled "
                             "SparkGathered LevelUp");
    REQUIRE(events.size() == 6u);
    CHECK(events[0].id == biter);
    CHECK(events[2].id == biter);
    CHECK(events[5].count == 2);
    CHECK(world.clock == 1);
    CHECK(world.caver.health == doctest::Approx(46.0f));
    CHECK(world.crawlers.empty());
    // The level's offer is drawn at the end of the step that brought it.
    CHECK(world.level.owed == 1);
    REQUIRE(world.level.offer.has_value());

    // While it waits, the run is held: a step does nothing at all.
    World held = world;
    for (int32_t i = 0; i < 100; ++i) {
        playStep(world, tuning, play, Steer{100, 0}, events);
    }
    CHECK(events.size() == 6u);
    CHECK(world.clock == held.clock);
    CHECK(world.caver.pos == held.caver.pos);
    CHECK(world.caver.safe == held.caver.safe);
    CHECK(world.lamp.reach == held.lamp.reach);
    CHECK(world.sparks.size() == held.sparks.size());

    // The caver was hurt in the step that brought the level, so after the
    // card it stays safe for the rest of its 0.8 seconds, not just 0.5.
    takeCard(world, tuning, play, 0);
    CHECK(world.caver.safe == stepsFor(0.8f));
}

TEST_CASE("A crawler the pick kills is gone before Hot Wick burns, which "
          "then burns the rest") {
    Tuning tuning = noCrawlers();
    World world = playingWorld(tuning);
    levelOf(world, Upgrade::hot_wick) = 1;
    // Both are in the heart of the light, but only one is within reach.
    int32_t struck = addCrawler(world, tuning, Vec2{20.0f, 0.0f}).id;
    int32_t burned = addCrawler(world, tuning, Vec2{0.0f, 45.0f}).id;
    Rng play(5, 2);
    std::vector<Event> events;
    playStep(world, tuning, play, Steer{}, events);
    CHECK(kindsOf(events) ==
          "Swing CreatureHurt CreatureKilled CreatureHurt");
    REQUIRE(events.size() == 4u);
    CHECK(events[2].id == struck);
    CHECK(events[3].id == burned);
    CHECK(events[3].by == HurtBy::HotWick);
}

TEST_CASE("\"If your health reaches 0 first, the caver falls\", and nothing "
          "else happens in that step") {
    Tuning tuning = noCrawlers();
    World world = playingWorld(tuning);
    world.caver.health = 3.0f;
    world.level.sparks = 4;
    levelOf(world, Upgrade::hot_wick) = 1;
    levelOf(world, Upgrade::second_wind) = 3;
    addCrawler(world, tuning, Vec2{10.0f, 0.0f});
    // Within reach, and in the heart of the light, but never struck.
    int32_t spared = addCrawler(world, tuning, Vec2{-20.0f, 0.0f}).id;
    addSpark(world, Vec2{0.0f, 2.0f});
    Rng play(5, 2);
    std::vector<Event> events;
    playStep(world, tuning, play, Steer{}, events);
    CHECK(kindsOf(events) == "CaverHurt Fall");
    REQUIRE(events.size() == 2u);
    CHECK(events[1].at == world.caver.pos);
    CHECK(world.caver.health == 0.0f);
    CHECK(healthOf(world, spared) == 9.0f);
    CHECK(world.sparks.size() == 1u);
    CHECK(world.level.sparks == 4);
    CHECK_FALSE(world.level.offer.has_value());
}

TEST_CASE("\"At 10:00 the dark draws back\" before anything else can "
          "happen in that step") {
    Tuning tuning = noCrawlers();
    World world = playingWorld(tuning);
    world.clock = clockAt(10, 0) - 1;
    world.level.sparks = 4;
    addCrawler(world, tuning, Vec2{10.0f, 0.0f});
    addSpark(world, Vec2{0.0f, 2.0f});
    Rng play(5, 2);
    std::vector<Event> events;
    playStep(world, tuning, play, Steer{}, events);
    CHECK(kindsOf(events) == "Win");
    CHECK(world.clock == clockAt(10, 0));
    CHECK(world.caver.health == 50.0f);
    CHECK(crawlerAt(world, 0).health == 9.0f);
    CHECK(world.level.sparks == 4);
}

TEST_CASE("\"Crawlers come out of the dark from the start\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(5, 2);
    std::vector<Event> events;
    for (int32_t step = 0; step < 2 * kStepsPerSecond; ++step) {
        playStep(world, tuning, play, Steer{}, events);
    }
    CHECK(world.crawlers.size() >= 1u);
    CHECK(world.clock == 2 * kStepsPerSecond);
}

TEST_CASE("On the title nothing moves, and \"You can walk while it "
          "flares\"") {
    Run run(31);
    stepRun(run, 300, Steer{100, 0});
    CHECK(run.world().caver.pos == Vec2{});
    CHECK(run.world().lamp.reach == 46.0f);
    run.light();
    stepRun(run, 60, Steer{100, 0});
    CHECK(run.phase() == Phase::Lighting);
    CHECK(run.world().caver.pos.x > 5.0f);
    CHECK(run.world().clock == 0);
    CHECK(run.world().crawlers.empty());
    CHECK(run.world().lamp.reach > 46.0f);
    // The lamp settles at 150 as play begins.
    stepRun(run, stepsFor(1.1f) - 60, Steer{100, 0});
    CHECK(run.phase() == Phase::Playing);
    CHECK(run.world().lamp.reach == doctest::Approx(150.0f));
}

TEST_CASE("\"Each new level holds the run still and offers three upgrade "
          "cards. You take one.\"") {
    Tuning tuning = quickLevels();
    Run run(2718, tuning);
    startPlaying(run);
    REQUIRE(stepUntilOffered(run));
    run.takeEvents();
    Offer offer = *run.offer();
    uint64_t fingerprint = run.fingerprint();
    int32_t clock = run.world().clock;
    int32_t phaseSteps = run.phaseSteps();
    stepRun(run, 100, Steer{100, 100});
    CHECK(run.fingerprint() == fingerprint);
    CHECK(run.world().clock == clock);
    CHECK(run.phaseSteps() == phaseSteps);
    CHECK(run.takeEvents().empty());
    CHECK(run.offer() == offer);

    run.choose(0);
    CHECK(run.world().upgrades[static_cast<size_t>(offer[0])] == 1);
    const Call& last = run.record().calls.back();
    CHECK(last.kind == CallKind::Choose);
    CHECK(last.place == 0);
    while (run.offer()) {
        run.choose(0);
    }
    // "When the run goes on, nothing can hurt you for 0.5 seconds."
    CHECK(run.world().caver.safe >= stepsFor(0.5f));
    run.step(Steer{});
    CHECK(run.world().clock == clock + 1);
}

TEST_CASE("A choice made with no offer waiting changes nothing but the "
          "record") {
    Run run(4);
    startPlaying(run);
    uint64_t fingerprint = run.fingerprint();
    run.choose(1);
    run.choose(7);
    CHECK(run.fingerprint() == fingerprint);
    const std::vector<Call>& calls = run.record().calls;
    REQUIRE(calls.size() >= 2u);
    CHECK(calls[calls.size() - 2].kind == CallKind::Choose);
    CHECK(calls[calls.size() - 2].place == 1);
    CHECK(calls.back().place == 7);
}

TEST_CASE("A record with choices in it replays to the same fingerprint") {
    Tuning tuning = quickLevels();
    Run run(99, tuning);
    startPlaying(run);
    int32_t choices = 0;
    for (int32_t step = 0; step < 40 * kStepsPerSecond; ++step) {
        if (run.offer()) {
            run.choose(choices % 3);
            ++choices;
        } else {
            run.step(wandering(step));
        }
    }
    REQUIRE(choices >= 3);
    std::optional<Run> again = replay(run.record(), tuning);
    REQUIRE(again.has_value());
    CHECK(again->fingerprint() == run.fingerprint());
    CHECK(again->world().upgrades == run.world().upgrades);
    CHECK(again->world().clock == run.world().clock);

    // As text, a choice is a line of its own, and reads back the same.
    std::string text = writeRecord(run.record());
    CHECK(text.find("\nchoose 1\n") != std::string::npos);
    std::optional<Record> read = readRecord(text);
    REQUIRE(read.has_value());
    CHECK(*read == run.record());
}

TEST_CASE("A record's choice lines must be whole and sound") {
    const std::string good = "wickstand record\nversion 0.1.0\nseed 7\n";
    CHECK(readRecord(good + "choose 0\nchoose 2\n").has_value());
    const char* badLines[] = {"choose", "choose x", "choose 1 2",
                              "choose 99999999999"};
    for (const char* line : badLines) {
        CAPTURE(std::string(line));
        CHECK_FALSE(readRecord(good + line + "\n").has_value());
    }
}

TEST_CASE("\"When your health reaches 0, the caver falls\", the clock "
          "stops, and \"its lamp gutters out over 2.6 seconds\"") {
    Tuning tuning;
    tuning.caverHealth = 1.0f;
    tuning.crawlerRate = 4.0f;
    Run run(1234, tuning);
    startPlaying(run);
    std::vector<Event> last;
    for (int32_t i = 0; i < 60 * kStepsPerSecond; ++i) {
        while (run.offer()) {
            run.choose(0);
        }
        run.step(Steer{});
        last = run.takeEvents();
        if (run.phase() != Phase::Playing) {
            break;
        }
    }
    REQUIRE(run.phase() == Phase::Falling);
    std::string kinds = kindsOf(last);
    REQUIRE(kinds.size() >= std::string("CaverHurt Fall").size());
    CHECK(kinds.substr(kinds.size() - 14) == "CaverHurt Fall");
    int32_t clock = run.world().clock;
    int32_t outSteps = stepsFor(2.6f);
    stepRun(run, outSteps - 1);
    CHECK(run.phase() == Phase::Falling);
    stepRun(run, 1);
    CHECK(run.phase() == Phase::Over);
    CHECK(run.world().lamp.reach == 0.0f);
    stepRun(run, 600);
    CHECK(run.phase() == Phase::Over);
    CHECK(run.world().clock == clock);
    CHECK(run.world().caver.health == 0.0f);
    // After the fall, nothing more happens to report.
    CHECK(run.takeEvents().empty());
}

TEST_CASE("After the win, nothing comes out of the dark, nothing is hurt, "
          "and the light swells") {
    Tuning tuning;
    tuning.runSeconds = 6.0f;
    tuning.crawlerRate = 4.0f;
    Run run(77, tuning);
    startPlaying(run);
    playOn(run, 6 * kStepsPerSecond);
    REQUIRE(run.phase() == Phase::Won);
    std::vector<Event> events = run.takeEvents();
    CHECK(only(events, EventKind::Win).size() == 1u);
    REQUIRE_FALSE(events.empty());
    CHECK(events.back().kind == EventKind::Win);
    int32_t cameOut = crawlersSoFar(run);
    REQUIRE_FALSE(run.world().crawlers.empty());
    stepRun(run, 2 * kStepsPerSecond);
    // A card taken on the way may have been Bright Lamp.
    float brighter =
        20.0f * static_cast<float>(
                    run.world().upgrades[static_cast<size_t>(
                        Upgrade::bright_lamp)]);
    CHECK(run.world().lamp.reach == doctest::Approx(138.0f + brighter));
    stepRun(run, 7 * kStepsPerSecond);
    for (const Event& event : run.takeEvents()) {
        CHECK(event.kind == EventKind::SparkGathered);
    }
    CHECK(crawlersSoFar(run) == cameOut);
    CHECK(run.world().crawlers.empty());
    CHECK(run.world().sparks.empty());
    CHECK(run.world().clock == 6 * kStepsPerSecond);
    CHECK(run.phase() == Phase::Won);
}

TEST_CASE("Whole runs: the same seed and steering give the same events "
          "twice over, within the design's limits") {
    for (uint64_t seed : {11ull, 2026ull}) {
        CAPTURE(seed);
        Run a(seed);
        Run b(seed);
        a.light();
        b.light();
        for (int32_t step = 0; step < 75 * kStepsPerSecond; ++step) {
            if (a.offer()) {
                a.choose(step % 3);
                b.choose(step % 3);
            } else {
                a.step(wandering(step));
                b.step(wandering(step));
            }
            std::vector<Event> events = a.takeEvents();
            REQUIRE(kindsOf(events) == kindsOf(b.takeEvents()));
            REQUIRE(a.fingerprint() == b.fingerprint());
            const World& world = a.world();
            // "No more than 300 creatures are out at once", crawlers and
            // bats together.
            REQUIRE(creaturesIn(world) <= 300u);
            // "Only one bat is in its tell or its swoop at a time."
            REQUIRE(inTurn(world) <= 1);
            // The caver's health stays between 0 and its most.
            REQUIRE(world.caver.health >= 0.0f);
            REQUIRE(world.caver.health <= world.caver.maxHealth);
            // Every creature keeps an id of its own, in order, and no bat
            // shares one with a crawler.
            for (size_t i = 1; i < world.crawlers.size(); ++i) {
                REQUIRE(world.crawlers[i - 1].id < world.crawlers[i].id);
            }
            for (size_t i = 0; i < world.bats.size(); ++i) {
                if (i > 0) {
                    REQUIRE(world.bats[i - 1].id < world.bats[i].id);
                }
                REQUIRE(crawlerWithId(world, world.bats[i].id) == nullptr);
            }
        }
        std::optional<Run> again = replay(a.record());
        REQUIRE(again.has_value());
        CHECK(again->fingerprint() == a.fingerprint());
    }
}

TEST_CASE("A run's fingerprint takes in the whole world, not just its "
          "clock") {
    Run right(8);
    Run left(8);
    right.light();
    left.light();
    stepRun(right, 60, Steer{100, 0});
    stepRun(left, 60, Steer{-100, 0});
    REQUIRE(right.phase() == left.phase());
    REQUIRE(right.phaseSteps() == left.phaseSteps());
    REQUIRE(right.world().clock == left.world().clock);
    CHECK(right.fingerprint() != left.fingerprint());
}
