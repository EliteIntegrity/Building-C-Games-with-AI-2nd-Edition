// Tests of the flow's dev screen, for us rather than the player: F1 brings
// it up and takes it down, the run waits while it's up, its lines set the
// caver's health, give an upgrade and skip ahead, each a call on the run,
// and its last asks the app to save the record so far, which replays to
// the run it shows. They share the helpers in flow_scripts.h with the
// flow's other tests.
#include <doctest/doctest.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "flow_scripts.h"
#include "rules/record.h"

namespace {

// Returns the design's numbers with no crawlers coming out of the dark at
// their steady rate, and no Drip Bats, so that a run changes only as a test
// makes it, though the rings still come.
Tuning stillDark() {
    Tuning tuning;
    tuning.crawlerRate = 0.0f;
    tuning.crawlerRateGrowth = 0.0f;
    tuning.crawlerRateCurve = 0.0f;
    tuning.mostBats.fill(0);
    return tuning;
}

// Returns a flow whose run has been lit and played for three seconds, with
// the caver standing still, by the given numbers.
Flow playingFlow(const Tuning& tuning = stillDark()) {
    Flow flow(41, true, tuning);
    flow.press(Command::Confirm);
    for (int32_t frame = 0; frame < 3 * 60; ++frame) {
        flow.advance(kFrame, Steer{});
    }
    REQUIRE(flow.run().phase() == Phase::Playing);
    return flow;
}

// Presses one command a number of times.
void pressTimes(Flow& flow, Command command, int32_t times) {
    for (int32_t i = 0; i < times; ++i) {
        flow.press(command);
    }
}

// Says whether any call in the flow's run's record is of a kind.
bool anyCall(const Flow& flow, CallKind kind) {
    for (const Call& call : flow.run().record().calls) {
        if (call.kind == kind) {
            return true;
        }
    }
    return false;
}

// Returns the last call in the flow's run's record. If there's none, it
// stops the test, rather than the whole test program.
Call lastCall(const Flow& flow) {
    const std::vector<Call>& calls = flow.run().record().calls;
    REQUIRE_FALSE(calls.empty());
    return calls.back();
}

} // namespace

TEST_CASE("F1 brings up the dev screen and takes it down, and while it's up "
          "the run is held, and the time that passes is dropped") {
    Flow flow = playingFlow();
    const int32_t clock = flow.run().world().clock;
    const int64_t steps = stepsRun(flow);
    flow.press(Command::Dev);
    CHECK(flow.devUp());
    for (int32_t frame = 0; frame < 60; ++frame) {
        flow.advance(kFrame, Steer{100, 0});
    }
    CHECK(flow.run().world().clock == clock);
    CHECK(stepsRun(flow) == steps);
    CHECK(flow.steps() == steps);
    flow.press(Command::Dev);
    CHECK_FALSE(flow.devUp());
    // The run goes on with no time to catch up: a frame runs its two steps.
    flow.advance(kFrame, Steer{});
    CHECK(stepsRun(flow) == steps + 2);
}

TEST_CASE("Back takes the dev screen down, rather than quitting") {
    Flow flow = playingFlow();
    flow.press(Command::Dev);
    flow.press(Command::Back);
    CHECK_FALSE(flow.devUp());
    CHECK_FALSE(flow.quitting());
    // With it down, Back pauses the run, and on the pause screen it quits.
    flow.press(Command::Back);
    CHECK(flow.paused());
    CHECK_FALSE(flow.quitting());
    flow.press(Command::Back);
    CHECK(flow.quitting());
}

TEST_CASE("On the title, F1 brings up the dev screen rather than lighting "
          "the lamp, and its commands make no call there") {
    Flow flow(8, true);
    flow.press(Command::Dev);
    CHECK(flow.devUp());
    CHECK(flow.run().phase() == Phase::Title);
    CHECK_FALSE(flow.devCommandsAct());
    for (int32_t line = 0; line < 3; ++line) {
        flow.press(Command::Confirm);
        flow.press(Command::Down);
    }
    CHECK_FALSE(anyCall(flow, CallKind::Health));
    CHECK_FALSE(anyCall(flow, CallKind::Give));
    CHECK_FALSE(anyCall(flow, CallKind::Skip));
    CHECK(flow.run().phase() == Phase::Title);
    // Once it's down, any key lights the lamp again.
    flow.press(Command::Dev);
    flow.press(Command::Other);
    CHECK(flow.run().phase() == Phase::Lighting);
}

TEST_CASE("Up and Down pick the dev screen's lines, coming round at either "
          "end") {
    Flow flow = playingFlow();
    flow.press(Command::Dev);
    CHECK(flow.dev().line == DevLine::Health);
    flow.press(Command::Down);
    CHECK(flow.dev().line == DevLine::Give);
    flow.press(Command::Down);
    CHECK(flow.dev().line == DevLine::Skip);
    flow.press(Command::Down);
    CHECK(flow.dev().line == DevLine::Save);
    flow.press(Command::Down);
    CHECK(flow.dev().line == DevLine::Health);
    flow.press(Command::Up);
    CHECK(flow.dev().line == DevLine::Save);
}

TEST_CASE("The dev screen's first line sets the caver's health, from its "
          "own, 5 at a time, within 0 and its most") {
    Flow flow = playingFlow();
    flow.press(Command::Dev);
    CHECK(flow.dev().health == 50);
    flow.press(Command::Right);
    CHECK(flow.dev().health == 50);
    pressTimes(flow, Command::Left, 3);
    CHECK(flow.dev().health == 35);
    flow.press(Command::Confirm);
    CHECK(flow.run().world().caver.health == 35.0f);
    Call set;
    set.kind = CallKind::Health;
    set.value = 35;
    CHECK(lastCall(flow) == set);
    pressTimes(flow, Command::Left, 20);
    CHECK(flow.dev().health == 0);
    // Brought up again, it starts from the caver's health as it is then.
    flow.press(Command::Dev);
    flow.press(Command::Dev);
    CHECK(flow.dev().health == 35);
}

TEST_CASE("The dev screen's second line gives the upgrade it's set to, "
          "going round them all") {
    Flow flow = playingFlow();
    flow.press(Command::Dev);
    flow.press(Command::Down);
    CHECK(flow.dev().upgrade == Upgrade::quick_hands);
    flow.press(Command::Left);
    CHECK(flow.dev().upgrade == Upgrade::field_dressing);
    pressTimes(flow, Command::Right, 9);
    CHECK(flow.dev().upgrade == Upgrade::hot_wick);
    flow.press(Command::Confirm);
    CHECK(taken(flow, Upgrade::hot_wick) == 1);
    Call give;
    give.kind = CallKind::Give;
    give.value = static_cast<int32_t>(Upgrade::hot_wick);
    CHECK(lastCall(flow) == give);
}

TEST_CASE("The dev screen's third line skips to the time it's set to, from "
          "the first ring's, 15 seconds a notch, and the ring comes once "
          "it's down") {
    Flow flow = playingFlow();
    flow.press(Command::Dev);
    pressTimes(flow, Command::Down, 2);
    CHECK(flow.dev().skipTo == 150);
    flow.press(Command::Right);
    CHECK(flow.dev().skipTo == 165);
    pressTimes(flow, Command::Left, 2);
    CHECK(flow.dev().skipTo == 135);
    pressTimes(flow, Command::Left, 20);
    CHECK(flow.dev().skipTo == 0);
    pressTimes(flow, Command::Right, 50);
    CHECK(flow.dev().skipTo == 600);
    pressTimes(flow, Command::Left, 30);
    CHECK(flow.dev().skipTo == 150);
    flow.press(Command::Confirm);
    CHECK(flow.run().world().clock == 150 * kStepsPerSecond - 1);
    flow.press(Command::Dev);
    flow.advance(kFrame, Steer{});
    bool ring = false;
    for (const Event& event : flow.events()) {
        ring = ring || (event.kind == EventKind::Ring && event.count == 1);
    }
    CHECK(ring);
}

TEST_CASE("The dev screen's last line asks the app to save the record so "
          "far, and shows how that went") {
    Flow flow = playingFlow();
    flow.press(Command::Dev);
    pressTimes(flow, Command::Down, 3);
    CHECK_FALSE(flow.saveWanted());
    flow.press(Command::Confirm);
    CHECK(flow.saveWanted());
    // Its record holds two calls: the lamp lit, and a row of steps.
    CHECK(flow.recordName() == "seed-41-step-" +
                                   std::to_string(stepsRun(flow)) +
                                   "-call-2.txt");
    flow.recordSaved("records/seed-41-step-360-call-2.txt");
    CHECK_FALSE(flow.saveWanted());
    CHECK(flow.dev().savedAs == "records/seed-41-step-360-call-2.txt");
    CHECK_FALSE(flow.dev().saveFailed);
    // A save that couldn't be made says so.
    flow.press(Command::Confirm);
    CHECK(flow.dev().savedAs.empty());
    flow.recordSaved("");
    CHECK(flow.dev().saveFailed);
    // Brought up again, it has no note of the last save.
    flow.press(Command::Dev);
    flow.press(Command::Dev);
    CHECK_FALSE(flow.dev().saveFailed);
    CHECK(flow.dev().savedAs.empty());
}

TEST_CASE("Two records saved at one step get names of their own when a call "
          "comes between them, as a dev screen's command or a card does") {
    // Saves the record so far from the dev screen, as the app would, and
    // returns the name it went under. The screen is up, on its last line.
    auto save = [](Flow& flow) {
        flow.press(Command::Confirm);
        REQUIRE(flow.saveWanted());
        const std::string name = flow.recordName();
        flow.recordSaved("records/" + name);
        return name;
    };

    SUBCASE("A dev screen's command") {
        Flow flow = playingFlow();
        const int64_t steps = stepsRun(flow);
        flow.press(Command::Dev);
        flow.press(Command::Up);
        const std::string first = save(flow);
        // The health, 5 lower, while the run is held, so at the same step.
        flow.press(Command::Down);
        flow.press(Command::Left);
        flow.press(Command::Confirm);
        REQUIRE(anyCall(flow, CallKind::Health));
        flow.press(Command::Up);
        const std::string second = save(flow);
        CHECK(stepsRun(flow) == steps);
        CHECK(first == "seed-41-step-" + std::to_string(steps) +
                           "-call-2.txt");
        CHECK(second == "seed-41-step-" + std::to_string(steps) +
                            "-call-3.txt");
    }
    SUBCASE("A card chosen") {
        Flow flow = cardsUp(5);
        flow.advance(kCardsWait, Steer{});
        const int64_t steps = stepsRun(flow);
        flow.press(Command::Dev);
        flow.press(Command::Up);
        const std::string first = save(flow);
        flow.press(Command::Dev);
        flow.press(Command::Card1);
        REQUIRE(lastChose(flow, 0));
        // Brought up again, the dev screen is still on its last line.
        flow.press(Command::Dev);
        const std::string second = save(flow);
        CHECK(stepsRun(flow) == steps);
        CHECK(second != first);
    }
}

TEST_CASE("A record saved from the dev screen replays to the run it shows") {
    Flow flow = playingFlow(Tuning{});
    flow.press(Command::Dev);
    pressTimes(flow, Command::Left, 6);
    flow.press(Command::Confirm);
    flow.press(Command::Down);
    pressTimes(flow, Command::Right, 6);
    flow.press(Command::Confirm);
    flow.press(Command::Down);
    flow.press(Command::Confirm);
    flow.press(Command::Dev);
    for (int32_t frame = 0; frame < 2 * 60; ++frame) {
        flow.advance(kFrame, Steer{0, 100});
    }
    flow.press(Command::Dev);
    REQUIRE(anyCall(flow, CallKind::Health));
    REQUIRE(anyCall(flow, CallKind::Give));
    REQUIRE(anyCall(flow, CallKind::Skip));
    std::optional<Record> record = readRecord(writeRecord(flow.run().record()));
    REQUIRE(record.has_value());
    std::optional<Run> again = replay(*record, flow.tuning());
    REQUIRE(again.has_value());
    CHECK(again->fingerprint() == flow.run().fingerprint());
    CHECK(again->world().clock == flow.run().world().clock);
}

TEST_CASE("While the dev screen is up, the cards wait, the pointer and the "
          "cards' keys do nothing, and its commands make no call") {
    Flow flow = cardsUp(5);
    const Offer offer = *flow.run().offer();
    flow.press(Command::Dev);
    flow.advance(2 * kCardsWait, Steer{});
    flow.press(Command::Card1);
    flow.point(middleOf(1), true);
    CHECK(flow.run().offer() == offer);
    CHECK_FALSE(flow.devCommandsAct());
    flow.press(Command::Confirm);
    CHECK_FALSE(anyCall(flow, CallKind::Health));
    // The cards' wait didn't run out behind the dev screen.
    flow.press(Command::Dev);
    CHECK_FALSE(flow.cardsReady());
    flow.advance(kCardsWait, Steer{});
    CHECK(flow.cardsReady());
}

TEST_CASE("The steps the flow counts are those its run's record holds, "
          "held ones and all") {
    Flow flow(8, true, quickCards());
    for (int32_t i = 0; i < 600; ++i) {
        if (i == 30) {
            flow.press(Command::Confirm);
        }
        if (flow.cardsReady()) {
            flow.press(Command::Card2);
        }
        flow.advance(kFrame, Steer{0, i % 200 < 100 ? 100 : -100});
    }
    int64_t steps = 0;
    for (const Call& call : flow.run().record().calls) {
        steps += call.kind == CallKind::Step ? call.count : 0;
    }
    CHECK(steps > 0);
    CHECK(flow.steps() == steps);
}
