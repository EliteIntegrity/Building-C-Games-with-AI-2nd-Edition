// Tests of the flow, driven by scripted commands and frame times, and of
// the layout that drawing and clicking share.
// The cards have tests of their own, in flow_card_tests.cpp, and both
// files share the helpers in flow_scripts.h.
#include <doctest/doctest.h>

#include <cstdint>
#include <vector>

#include "flow_scripts.h"

TEST_CASE("The flow starts on the title, and any press but Back lights the "
          "lamp") {
    Flow flow(8, true);
    CHECK(flow.run().phase() == Phase::Title);
    flow.press(Command::Other);
    CHECK(flow.run().phase() == Phase::Lighting);
    CHECK_FALSE(flow.quitting());

    Flow other(8, true);
    other.press(Command::Confirm);
    CHECK(other.run().phase() == Phase::Lighting);
}

TEST_CASE("The run that the flow makes comes from the seed it's given") {
    Flow flow(31337, true);
    CHECK(flow.run().record().seed == uint64_t{31337});
}

TEST_CASE("Back quits, but not in the browser, where the game can't") {
    Flow windows(8, true);
    windows.press(Command::Back);
    CHECK(windows.quitting());

    Flow browser(8, false);
    browser.press(Command::Back);
    CHECK_FALSE(browser.quitting());
    CHECK(browser.run().phase() == Phase::Title);
}

TEST_CASE("The flow runs 120 steps for each second, whatever the frame "
          "rate") {
    CHECK(aSecondOfFrames(30) == 120);
    CHECK(aSecondOfFrames(60) == 120);
    CHECK(aSecondOfFrames(120) == 120);
    CHECK(aSecondOfFrames(144) == 120);
    CHECK(aSecondOfFrames(240) == 120);
    CHECK(aSecondOfFrames(1000) == 120);
}

TEST_CASE("Time too short for a step is kept until a step is due") {
    Flow flow(1, true);
    flow.advance(kSecond / 120, Steer{});
    CHECK(stepsRun(flow) == 0);
    flow.advance(1, Steer{});
    CHECK(stepsRun(flow) == 1);
}

TEST_CASE("A frame runs at most a quarter of a second's steps, so a stall "
          "drops time") {
    Flow flow(1, true);
    flow.advance(5 * kSecond, Steer{});
    CHECK(stepsRun(flow) == 30);
    // The time beyond the quarter isn't caught up later.
    flow.advance(kSecond / 120 + 1, Steer{});
    CHECK(stepsRun(flow) == 31);
}

TEST_CASE("Time that runs backwards runs no steps") {
    Flow flow(1, true);
    flow.advance(-kSecond, Steer{});
    CHECK(stepsRun(flow) == 0);
    flow.advance(kSecond / 4, Steer{});
    CHECK(stepsRun(flow) == 30);
}

TEST_CASE("The flow steps the run with the steering it's given") {
    Flow flow(1, true);
    flow.advance(kSecond / 10, Steer{-100, 100});
    const std::vector<Call>& calls = flow.run().record().calls;
    REQUIRE(calls.size() == 1u);
    CHECK(calls[0].x == -100);
    CHECK(calls[0].y == 100);
    CHECK(calls[0].count == 12);
}

TEST_CASE("Once lit, the run's clock keeps real time") {
    Flow flow(1, true);
    flow.press(Command::Confirm);
    // The lamp flares for 1.1 seconds, then the clock starts.
    for (int i = 0; i < 66 + 60 * 3; ++i) {
        flow.advance(kSecond / 60, Steer{});
    }
    int32_t clock = flow.run().world().clock;
    CHECK(clock >= 3 * kStepsPerSecond - 2);
    CHECK(clock <= 3 * kStepsPerSecond);
}

TEST_CASE("The view fits a window in whole steps, with bars to keep its "
          "shape") {
    ViewFit fit = fitView(1280, 720);
    CHECK(fit.scale == 2.0f);
    CHECK(fit.x == 0.0f);
    CHECK(fit.y == 0.0f);
    CHECK(fit.width == 1280.0f);
    CHECK(fit.height == 720.0f);

    CHECK(fitView(640, 360).scale == 1.0f);
    CHECK(fitView(1920, 1080).scale == 3.0f);
    CHECK(fitView(2560, 1440).scale == 4.0f);

    // A laptop's 1366 by 768 shows the view at twice its size, in bars.
    fit = fitView(1366, 768);
    CHECK(fit.scale == 2.0f);
    CHECK(fit.x == 43.0f);
    CHECK(fit.y == 24.0f);

    // A wide screen has bars at its sides.
    fit = fitView(2560, 1080);
    CHECK(fit.scale == 3.0f);
    CHECK(fit.x == 320.0f);
    CHECK(fit.y == 0.0f);

    // A window a pixel short of twice the size stays at the view's size.
    fit = fitView(1279, 720);
    CHECK(fit.scale == 1.0f);
    CHECK(fit.x == 319.0f);
    CHECK(fit.y == 180.0f);
}

TEST_CASE("Only a window smaller than the view shrinks it, by a step that "
          "isn't whole") {
    ViewFit fit = fitView(320, 180);
    CHECK(fit.scale == 0.5f);
    CHECK(fit.width == 320.0f);
    CHECK(fit.height == 180.0f);

    fit = fitView(480, 360);
    CHECK(fit.scale == 0.75f);
    CHECK(fit.width == 480.0f);
    CHECK(fit.height == 270.0f);
    CHECK(fit.y == 45.0f);
}

TEST_CASE("A window with no size shows nothing") {
    ViewFit fit = fitView(0, 0);
    CHECK(fit.scale == 0.0f);
    CHECK(fit.width == 0.0f);
    CHECK(fit.height == 0.0f);
}

TEST_CASE("The flow hands over what the run reported in each frame, "
          "once") {
    Flow flow(1, true);
    flow.press(Command::Confirm);
    flow.advance(kFrame, Steer{});
    REQUIRE_FALSE(flow.events().empty());
    CHECK(flow.events()[0].kind == EventKind::Lit);
    flow.advance(kFrame, Steer{});
    for (const Event& event : flow.events()) {
        CHECK(event.kind != EventKind::Lit);
    }
}

TEST_CASE("The three cards sit side by side in the view, and a point "
          "finds the card it's on") {
    for (int32_t place = 0; place < 3; ++place) {
        CAPTURE(place);
        Box box = cardBox(place);
        CHECK(box.x >= 0.0f);
        CHECK(box.y >= 0.0f);
        CHECK(box.x + box.w <= static_cast<float>(kViewWidth));
        CHECK(box.y + box.h <= static_cast<float>(kViewHeight));
        CHECK(cardAt(middleOf(place)) == place);
        CHECK(cardAt(Vec2{box.x, box.y}) == place);
        CHECK(cardAt(Vec2{box.x + box.w, box.y}) != place);
        if (place > 0) {
            Box before = cardBox(place - 1);
            CHECK(before.x + before.w < box.x);
            CHECK(before.y == box.y);
        }
    }
    Box left = cardBox(0);
    CHECK(cardAt(Vec2{left.x + left.w + 1.0f, left.y + 10.0f}) == -1);
    CHECK(cardAt(Vec2{}) == -1);
    CHECK(cardAt(Vec2{320.0f, left.y + left.h + 1.0f}) == -1);
}

TEST_CASE("A point in the window becomes a point in the view") {
    CHECK(toView(fitView(1280, 720), Vec2{640.0f, 360.0f}) ==
          Vec2{320.0f, 180.0f});
    // A laptop's 1366 by 768 shows the view at twice its size, in bars.
    ViewFit laptop = fitView(1366, 768);
    CHECK(toView(laptop, Vec2{43.0f, 24.0f}) == Vec2{});
    CHECK(toView(laptop, Vec2{243.0f, 124.0f}) == Vec2{100.0f, 50.0f});
    // A window with no size puts every point off the view.
    Vec2 nowhere = toView(fitView(0, 0), Vec2{10.0f, 10.0f});
    CHECK(cardAt(nowhere) == -1);
    CHECK(nowhere.x < 0.0f);
}

TEST_CASE("The results come 3.4 seconds after a fall, or 4.5 after a "
          "win, with the scene of the run's end before them") {
    Flow fell(5, true, quickFall());
    fell.press(Command::Confirm);
    playUntilEnded(fell);
    REQUIRE(fell.run().phase() == Phase::Falling);
    waitFor(fell, kFellResults - 1);
    CHECK_FALSE(fell.resultsUp());
    waitFor(fell, 1);
    CHECK(fell.resultsUp());

    Flow won(5, true, quickWin());
    won.press(Command::Confirm);
    playUntilEnded(won);
    REQUIRE(won.run().phase() == Phase::Won);
    waitFor(won, kWonResults - 1);
    CHECK_FALSE(won.resultsUp());
    waitFor(won, 1);
    CHECK(won.resultsUp());
}

TEST_CASE("Enter after the first second skips ahead to the results, and "
          "Enter on them goes again, straight into a new chamber") {
    Flow flow(5, true, quickFall());
    flow.press(Command::Confirm);
    playUntilEnded(flow);
    REQUIRE(flow.run().phase() == Phase::Falling);
    const uint64_t first = flow.run().record().seed;

    // "After a fall or a win, a press after the first second skips ahead."
    CHECK_FALSE(flow.resultsUp());
    flow.press(Command::Confirm);
    flow.advance(kSecond / 2, Steer{});
    flow.press(Command::Confirm);
    CHECK_FALSE(flow.resultsUp());
    flow.advance(kSecond / 2, Steer{});
    CHECK_FALSE(flow.resultsUp());

    // Only Enter skips ahead, and it doesn't go again as it does.
    const Command others[] = {Command::Card1, Command::Right,
                              Command::Other, Command::Restart};
    for (Command other : others) {
        flow.press(other);
    }
    CHECK_FALSE(flow.resultsUp());
    // Space, which takes a card as Enter does, does neither here.
    flow.press(Command::Choose);
    CHECK_FALSE(flow.resultsUp());
    flow.press(Command::Confirm);
    CHECK(flow.resultsUp());
    CHECK(flow.run().record().seed == first);
    // A second Enter at once, as in the same pump of events, or any Enter
    // before the results are on the screen in full, doesn't go again.
    flow.press(Command::Confirm);
    CHECK(flow.run().record().seed == first);
    waitFor(flow, kSecond);
    flow.press(Command::Confirm);
    CHECK(flow.run().record().seed == first);
    CHECK_FALSE(flow.canGoAgain());
    waitFor(flow, 2 * kSecond);
    REQUIRE(flow.canGoAgain());

    // Only Enter goes again: Space never does.
    for (Command other : others) {
        flow.press(other);
    }
    flow.press(Command::Choose);
    CHECK(flow.run().record().seed == first);

    // The new run has a seed of its own, and its lamp is lit at once.
    flow.press(Command::Confirm);
    CHECK(flow.run().record().seed != first);
    CHECK(flow.run().phase() == Phase::Lighting);
    CHECK(flow.run().world().clock == 0);
    CHECK(flow.run().world().caver.health ==
          flow.run().world().caver.maxHealth);
    CHECK_FALSE(flow.canGoAgain());
    flow.advance(kFrame, Steer{});
    REQUIRE_FALSE(flow.events().empty());
    CHECK(flow.events()[0].kind == EventKind::Lit);

    // Its own end waits for its own results again.
    playUntilEnded(flow);
    waitFor(flow, kSecond);
    CHECK_FALSE(flow.canGoAgain());
}

TEST_CASE("Once a run is won, Enter skips ahead and goes again too") {
    Flow flow(5, true, quickWin());
    flow.press(Command::Confirm);
    playUntilEnded(flow);
    REQUIRE(flow.run().phase() == Phase::Won);
    flow.advance(kSecond, Steer{});
    flow.press(Command::Confirm);
    CHECK(flow.run().phase() == Phase::Won);
    flow.press(Command::Confirm);
    CHECK(flow.run().phase() == Phase::Won);
    waitFor(flow, 3 * kSecond);
    flow.press(Command::Confirm);
    CHECK(flow.run().phase() == Phase::Lighting);
    CHECK(flow.run().record().seed != uint64_t{5});
}

TEST_CASE("The results' words wait for the view to drift and the scene to "
          "settle, however early the skip and however the frames stall, "
          "and Enter goes again only once they're in full") {
    for (const bool stalls : {false, true}) {
        CAPTURE(stalls);
        Flow fell(5, true, quickFall());
        fell.press(Command::Confirm);
        playUntilEnded(fell);
        REQUIRE(fell.run().phase() == Phase::Falling);
        fell.advance(kSecond, Steer{});
        fell.press(Command::Confirm);
        REQUIRE(fell.resultsUp());
        // Each stalled frame takes a second of the screens' time, but only
        // a quarter of the run's.
        bool wordsLit = false;
        for (int frame = 0; frame < 600 && !fell.canGoAgain(); ++frame) {
            fell.advance(stalls ? kSecond : kFrame, Steer{});
            if (fell.wordsFor() > 0) {
                // The lamp is out, so the eyes reach no farther than the
                // layout's test of the run's end allows.
                wordsLit = true;
                CHECK(fell.run().phase() == Phase::Over);
                CHECK(fell.resultsFor() >= kResultsDrift);
            }
            if (!fell.canGoAgain()) {
                fell.press(Command::Confirm);
                REQUIRE(fell.run().phase() != Phase::Lighting);
            }
        }
        CHECK(wordsLit);
        REQUIRE(fell.canGoAgain());
        CHECK(fell.wordsFor() >= kResultsFadeIn);
    }
    // After a win, they wait for its light to swell.
    Flow won(5, true, quickWin());
    won.press(Command::Confirm);
    playUntilEnded(won);
    REQUIRE(won.run().phase() == Phase::Won);
    won.advance(kSecond, Steer{});
    won.press(Command::Confirm);
    const int32_t swell = static_cast<int32_t>(
        won.tuning().winSwellSeconds * static_cast<float>(kStepsPerSecond));
    while (!won.canGoAgain()) {
        won.advance(kSecond, Steer{});
        if (won.wordsFor() > 0) {
            CHECK(won.run().phaseSteps() >= swell);
        }
    }
}

TEST_CASE("Enter goes again only once a run has ended, and each new seed "
          "follows from the last") {
    Flow a(5, true, quickFall());
    Flow b(5, true, quickFall());
    for (Flow* flow : {&a, &b}) {
        flow->press(Command::Confirm);
        flow->advance(kSecond / 4, Steer{});
        flow->press(Command::Confirm);
        CHECK(flow->run().phase() == Phase::Lighting);
        CHECK(flow->run().record().seed == uint64_t{5});
        playUntilEnded(*flow);
        flow->advance(kSecond, Steer{});
        // The first Enter skips ahead to the results, and the second goes
        // again, once they're in full.
        flow->press(Command::Confirm);
        waitFor(*flow, 3 * kSecond);
        flow->press(Command::Confirm);
    }
    CHECK(a.run().record().seed != uint64_t{5});
    CHECK(a.run().record().seed == b.run().record().seed);
}
