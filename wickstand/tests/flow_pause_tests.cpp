// Tests of the flow's pause screen: Esc or P pauses a run under way, the
// run is held while it's up, Enter or P goes on, R starts again and Esc
// quits, each noting its moment, and the run pauses itself when the window
// loses focus. They share the helpers in flow_scripts.h with the flow's
// other tests.
#include <doctest/doctest.h>

#include <cstdint>
#include <vector>

#include "flow_scripts.h"

namespace {

// Returns a flow whose run is lit and has been played for a second.
Flow playing(bool canQuit = true) {
    Flow flow(9, canQuit);
    flow.press(Command::Confirm);
    for (int32_t frame = 0; frame < 60; ++frame) {
        flow.advance(kFrame, Steer{});
    }
    return flow;
}

} // namespace

TEST_CASE("Esc or P pauses a run under way, noting it, and the run is "
          "held") {
    for (Command pause : {Command::Back, Command::Pause}) {
        Flow flow = playing();
        const int64_t steps = stepsRun(flow);
        flow.press(pause);
        CHECK(flow.paused());
        CHECK_FALSE(flow.quitting());
        flow.advance(kFrame, Steer{});
        CHECK(flow.moments() == std::vector<Moment>{Moment::Paused});
        // No time passes while it's paused, however long that is.
        for (int32_t frame = 0; frame < 60 * 3; ++frame) {
            flow.advance(kFrame, Steer{100, 0});
        }
        CHECK(stepsRun(flow) == steps);
        CHECK(flow.moments().empty());
    }
}

TEST_CASE("Enter or P goes on from the pause screen, noting it, and the "
          "run with it") {
    for (Command goOn : {Command::Confirm, Command::Pause}) {
        Flow flow = playing();
        flow.press(Command::Pause);
        flow.advance(kFrame, Steer{});
        const int64_t steps = stepsRun(flow);
        flow.press(goOn);
        CHECK_FALSE(flow.paused());
        flow.advance(kFrame, Steer{});
        CHECK(flow.moments() == std::vector<Moment>{Moment::Resumed});
        CHECK(stepsRun(flow) == steps + 2);
    }
    // Pausing and going on in one frame notes both, in order.
    Flow flow = playing();
    flow.press(Command::Pause);
    flow.press(Command::Pause);
    flow.advance(kFrame, Steer{});
    CHECK(flow.moments() ==
          std::vector<Moment>{Moment::Paused, Moment::Resumed});
}

TEST_CASE("Other presses on the pause screen do nothing") {
    Flow flow = playing();
    flow.press(Command::Pause);
    flow.advance(kFrame, Steer{});
    const uint64_t seed = flow.run().record().seed;
    const Command others[] = {Command::Card1, Command::Card2,
                              Command::Card3, Command::Left,
                              Command::Right, Command::Up,
                              Command::Down,  Command::Other};
    for (Command other : others) {
        flow.press(other);
    }
    flow.point(middleOf(0), true);
    flow.advance(kFrame, Steer{});
    CHECK(flow.paused());
    CHECK(flow.moments().empty());
    CHECK(flow.run().record().seed == seed);
}

TEST_CASE("R on the pause screen starts again in a new chamber, with its "
          "lamp lit") {
    Flow flow = playing();
    const uint64_t first = flow.run().record().seed;
    flow.press(Command::Restart);
    // R starts again only from the pause screen.
    CHECK(flow.run().record().seed == first);
    flow.press(Command::Pause);
    flow.press(Command::Restart);
    CHECK_FALSE(flow.paused());
    CHECK(flow.run().record().seed != first);
    CHECK(flow.run().phase() == Phase::Lighting);
    flow.advance(kFrame, Steer{});
    // The new run's lamp being lit says what happened, so no going on is
    // noted.
    CHECK(flow.moments() == std::vector<Moment>{Moment::Paused});
    REQUIRE_FALSE(flow.events().empty());
    CHECK(flow.events()[0].kind == EventKind::Lit);
    // A run started again ended in no fall or win, so it isn't tallied.
    CHECK_FALSE(flow.saveChanged());
}

TEST_CASE("Esc on the pause screen quits, but not in the browser") {
    Flow windows = playing();
    CHECK(windows.canQuit());
    windows.press(Command::Back);
    CHECK_FALSE(windows.quitting());
    windows.press(Command::Back);
    CHECK(windows.quitting());

    Flow browser = playing(false);
    // So the pause screen leaves out its quit line there.
    CHECK_FALSE(browser.canQuit());
    browser.press(Command::Back);
    browser.press(Command::Back);
    CHECK_FALSE(browser.quitting());
    CHECK(browser.paused());
}

TEST_CASE("The run pauses while its lamp is lighting and while the cards "
          "are up, but not on the title or once it has ended") {
    Flow lighting(9, true);
    lighting.press(Command::Confirm);
    REQUIRE(lighting.run().phase() == Phase::Lighting);
    lighting.press(Command::Pause);
    CHECK(lighting.paused());

    // Over the cards, going on brings them back as they were.
    Flow cards = cardsUp(9);
    cards.advance(kCardsWait, Steer{});
    cards.press(Command::Pause);
    CHECK(cards.paused());
    cards.press(Command::Card1);
    CHECK(cards.choosing());
    cards.press(Command::Confirm);
    CHECK_FALSE(cards.paused());
    CHECK(cards.choosing());
    cards.press(Command::Card1);
    CHECK(lastChose(cards, 0));

    // On the title, P lights the lamp, as any key does.
    Flow title(9, true);
    title.press(Command::Pause);
    CHECK_FALSE(title.paused());
    CHECK(title.run().phase() == Phase::Lighting);

    // Once a run has ended, Esc quits, as it does on the title.
    Flow ended(9, true, quickFall());
    ended.press(Command::Confirm);
    playUntilEnded(ended);
    ended.press(Command::Pause);
    CHECK_FALSE(ended.paused());
    ended.press(Command::Back);
    CHECK_FALSE(ended.paused());
    CHECK(ended.quitting());
}

TEST_CASE("The run pauses itself, as when the window loses focus, only "
          "while it's under way") {
    Flow flow = playing();
    flow.pauseIfPlaying();
    CHECK(flow.paused());
    // Pausing itself again leaves it paused, noting it once.
    flow.pauseIfPlaying();
    CHECK(flow.paused());
    flow.advance(kFrame, Steer{});
    CHECK(flow.moments() == std::vector<Moment>{Moment::Paused});

    Flow title(9, true);
    title.pauseIfPlaying();
    CHECK_FALSE(title.paused());
    CHECK(title.run().phase() == Phase::Title);

    Flow ended(9, true, quickFall());
    ended.press(Command::Confirm);
    playUntilEnded(ended);
    ended.pauseIfPlaying();
    CHECK_FALSE(ended.paused());
}

TEST_CASE("While the dev screen is up, Esc takes it down rather than "
          "pausing") {
    Flow flow = playing();
    flow.press(Command::Dev);
    flow.press(Command::Back);
    CHECK_FALSE(flow.devUp());
    CHECK_FALSE(flow.paused());
    // Over the pause screen, it comes and goes, leaving the run paused.
    flow.press(Command::Pause);
    flow.press(Command::Dev);
    flow.press(Command::Back);
    CHECK(flow.paused());
}

TEST_CASE("Starting again from the pause screen goes straight into "
          "lighting a new run, with a seed of its own and no steps yet, "
          "so the look starts it afresh") {
    Flow flow(5, true);
    flow.press(Command::Confirm);
    for (int32_t i = 0; i < 120; ++i) {
        flow.advance(kFrame, Steer{100, 0});
    }
    const uint64_t first = flow.run().record().seed;
    REQUIRE(flow.steps() > 0);
    flow.press(Command::Pause);
    flow.press(Command::Restart);
    CHECK(flow.run().phase() == Phase::Lighting);
    CHECK(flow.run().record().seed != first);
    CHECK(flow.steps() == 0);
}
