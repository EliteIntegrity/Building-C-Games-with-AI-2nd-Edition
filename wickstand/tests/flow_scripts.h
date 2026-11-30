// Helpers for the flow's tests, which drive a flow with scripted commands
// and frame times: the lengths of a second, a frame and the cards' wait;
// the two devices they try the flow on, one allowing everything and one
// allowing what a browser does; numbers that bring the cards, a fall or a
// win early; how long after a run's end the results come; ways to play a
// flow until its cards are up or its run has ended, or for a time; and
// ways to read what its run has done.
#pragma once

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "flow/flow.h"
#include "flow/layout.h"

// A second, in nanoseconds.
inline constexpr int64_t kSecond = 1'000'000'000;

// A frame at 60 frames a second, rounded up to a whole nanosecond, as
// SDL's clock is, so that it runs two steps.
inline constexpr int64_t kFrame = (kSecond + 59) / 60;

// How long the cards ignore presses after they appear, in nanoseconds.
inline constexpr int64_t kCardsWait = 400'000'000;

// A device that allows everything, as Windows does.
inline constexpr Device kAllowsAll{};

// A device that allows what a browser does: no quitting, no sound until a
// first press, and records handed over as downloads rather than saved
// beside the game. The app fills in the game's own, in src/app/devices.h,
// and the tests try both.
inline constexpr Device kLikeABrowser{.canQuit = false,
                                      .soundWaitsForPress = true,
                                      .recordsDownload = true};

// Returns the design's numbers with every spark a new level, crawlers
// coming quickly and a caver hard to fell, so that the cards come early.
inline Tuning quickCards() {
    Tuning tuning;
    tuning.levelSparks = 1.0f;
    tuning.levelSparksGrowth = 0.0f;
    tuning.levelSparksCurve = 0.0f;
    tuning.crawlerRate = 4.0f;
    tuning.caverHealth = 1000.0f;
    return tuning;
}

// Returns a flow whose run is lit and played, standing still, until the
// cards are up, for at most a minute. If they never come, it stops the
// test.
inline Flow cardsUp(uint64_t seed, const Tuning& tuning = quickCards()) {
    Flow flow(seed, true, tuning);
    flow.press(Command::Confirm);
    for (int32_t frame = 0; frame < 60 * 60 && !flow.choosing(); ++frame) {
        flow.advance(kFrame, Steer{});
    }
    REQUIRE(flow.choosing());
    return flow;
}

// Returns how many levels of one upgrade the flow's run has taken.
inline int32_t taken(const Flow& flow, Upgrade upgrade) {
    return flow.run().world().upgrades[static_cast<size_t>(upgrade)];
}

// Says whether the last call made on the flow's run was a choice of the
// card at a place.
inline bool lastChose(const Flow& flow, int32_t place) {
    const std::vector<Call>& calls = flow.run().record().calls;
    return !calls.empty() && calls.back().kind == CallKind::Choose &&
           calls.back().place == place;
}

// Returns the middle of a card, in the view's own pixels.
inline Vec2 middleOf(int32_t place) {
    Box box = cardBox(place);
    return Vec2{box.x + box.w / 2.0f, box.y + box.h / 2.0f};
}

// Returns the design's numbers with a caver who falls at the first bite,
// and crawlers coming quickly, so that a run ends early.
inline Tuning quickFall() {
    Tuning tuning;
    tuning.caverHealth = 1.0f;
    tuning.crawlerRate = 4.0f;
    return tuning;
}

// Returns the design's numbers with no crawlers and a run two seconds
// long, so that a run is won quickly.
inline Tuning quickWin() {
    Tuning tuning;
    tuning.runSeconds = 2.0f;
    tuning.crawlerRate = 0.0f;
    tuning.crawlerRateGrowth = 0.0f;
    tuning.crawlerRateCurve = 0.0f;
    return tuning;
}

// "The results come 3.4 seconds after a fall, or 4.5 seconds after a
// win", in nanoseconds.
inline constexpr int64_t kFellResults = 3'400'000'000;
inline constexpr int64_t kWonResults = 4'500'000'000;

// Lets a flow's frames run on for a time, in nanoseconds, a frame at a
// time, standing still.
inline void waitFor(Flow& flow, int64_t nanoseconds) {
    for (int64_t gone = 0; gone < nanoseconds; gone += kFrame) {
        flow.advance(nanoseconds - gone < kFrame ? nanoseconds - gone
                                                 : kFrame,
                     Steer{});
    }
}

// Says whether a flow's run has ended, by a fall or a win.
inline bool ended(const Flow& flow) {
    Phase phase = flow.run().phase();
    return phase == Phase::Falling || phase == Phase::Over ||
           phase == Phase::Won;
}

// Plays a lit flow, standing still and taking the left card whenever the
// cards are up, until its run ends, for at most a minute. If it never
// ends, it stops the test.
inline void playUntilEnded(Flow& flow) {
    for (int32_t frame = 0; frame < 60 * 60 && !ended(flow); ++frame) {
        if (flow.choosing()) {
            flow.advance(kCardsWait, Steer{});
            flow.press(Command::Card1);
        } else {
            flow.advance(kFrame, Steer{});
        }
    }
    REQUIRE(ended(flow));
}

// Returns how many steps the flow has run on its run, from its record.
inline int64_t stepsRun(const Flow& flow) {
    int64_t steps = 0;
    for (const Call& call : flow.run().record().calls) {
        if (call.kind == CallKind::Step) {
            steps += call.count;
        }
    }
    return steps;
}

// Plays frames of one length, for as many frames as there are in a second
// at a given rate, and returns how many steps they ran.
inline int64_t aSecondOfFrames(int64_t framesPerSecond) {
    Flow flow(1, true);
    // Each frame is rounded up to a whole nanosecond, as SDL's clock is.
    int64_t frame = (kSecond + framesPerSecond - 1) / framesPerSecond;
    for (int64_t i = 0; i < framesPerSecond; ++i) {
        flow.advance(frame, Steer{});
    }
    return stepsRun(flow);
}
