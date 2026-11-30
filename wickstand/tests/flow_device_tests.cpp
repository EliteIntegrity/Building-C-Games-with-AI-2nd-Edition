// Tests of what the flow does by what its device allows, as the app fills
// it in: on one that allows everything, as Windows does, and on one that
// allows what a browser does, where nothing quits, no sound plays until a
// first press, and the dev screen hands a record over as a download, and
// where a press that a browser doesn't count, such as Escape, leaves the
// sound waiting. And a minute away from a hidden page, which runs no steps
// once the run is paused, even if it goes on before the next frame. They
// share the helpers in flow_scripts.h with the flow's other tests.
#include <doctest/doctest.h>

#include <cstdint>
#include <vector>

#include "flow_scripts.h"

namespace {

// Returns a flow on a device, whose run has been lit and played for a
// second, after the press that a device whose sound waits needs first.
Flow playingOn(const Device& device) {
    Flow flow(9, device);
    if (flow.soundWaits()) {
        flow.press(Command::Other);
    }
    flow.press(Command::Confirm);
    for (int32_t frame = 0; frame < 60; ++frame) {
        flow.advance(kFrame, Steer{});
    }
    REQUIRE(flow.run().phase() == Phase::Lighting);
    return flow;
}

} // namespace

TEST_CASE("The flow keeps the device it's given, and the game quits only "
          "where its device allows") {
    Flow windows(8, kAllowsAll);
    CHECK(windows.device().canQuit);
    CHECK_FALSE(windows.device().recordsDownload);
    CHECK(windows.canQuit());
    windows.press(Command::Back);
    CHECK(windows.quitting());

    Flow browser(8, kLikeABrowser);
    CHECK_FALSE(browser.canQuit());
    CHECK(browser.device().recordsDownload);
    browser.press(Command::Other);
    browser.press(Command::Back);
    CHECK_FALSE(browser.quitting());
}

TEST_CASE("Where the sound waits for a press, the first press starts it "
          "and does nothing more") {
    Flow flow(8, kLikeABrowser);
    CHECK(flow.soundWaits());
    CHECK_FALSE(flow.soundMayStart());
    flow.advance(kFrame, Steer{});
    flow.press(Command::Confirm);
    // The lamp isn't lit, and nothing is noted.
    CHECK_FALSE(flow.soundWaits());
    CHECK(flow.soundMayStart());
    CHECK(flow.run().phase() == Phase::Title);
    flow.advance(kFrame, Steer{});
    CHECK(flow.moments().empty());
    // The next press lights it, as on any device.
    flow.press(Command::Confirm);
    CHECK(flow.run().phase() == Phase::Lighting);
}

TEST_CASE("Whatever the first press is, it only starts the sound") {
    for (Command first : {Command::Back, Command::Pause, Command::Mute,
                          Command::Dev, Command::Card1, Command::Other}) {
        CAPTURE(static_cast<int>(first));
        Flow flow(8, kLikeABrowser);
        flow.press(first);
        CHECK_FALSE(flow.soundWaits());
        CHECK(flow.run().phase() == Phase::Title);
        CHECK_FALSE(flow.devUp());
        CHECK_FALSE(flow.quitting());
        CHECK_FALSE(flow.save().soundOff);
        CHECK_FALSE(flow.saveChanged());
    }
}

TEST_CASE("A press that doesn't let the sound start, such as Escape, does "
          "nothing while it waits, so the title goes on asking") {
    Flow flow(8, kLikeABrowser);
    flow.press(Command::Back, false);
    flow.point(Vec2{100.0f, 100.0f}, true, false);
    flow.press(Command::Confirm, false);
    CHECK(flow.soundWaits());
    CHECK_FALSE(flow.soundMayStart());
    CHECK(flow.run().phase() == Phase::Title);
    CHECK_FALSE(flow.quitting());
    // A key or a click that lets it start does, and nothing more.
    flow.point(Vec2{100.0f, 100.0f}, true);
    CHECK_FALSE(flow.soundWaits());
    CHECK(flow.soundMayStart());
    CHECK(flow.run().phase() == Phase::Title);
    flow.press(Command::Confirm, false);
    CHECK(flow.run().phase() == Phase::Lighting);
}

TEST_CASE("With the sound off in the save, a press that doesn't let the "
          "sound start still lights the lamp, and the speakers wait for one "
          "that does") {
    Save off;
    off.soundOff = true;
    Flow flow(8, kLikeABrowser);
    flow.useSave(off);
    flow.press(Command::Confirm, false);
    CHECK(flow.run().phase() == Phase::Lighting);
    CHECK_FALSE(flow.soundMayStart());
    flow.press(Command::Mute);
    CHECK_FALSE(flow.save().soundOff);
    CHECK(flow.soundMayStart());
    CHECK_FALSE(flow.soundWaits());
}

TEST_CASE("A click is a first press too, but the pointer moving isn't") {
    Flow flow(8, kLikeABrowser);
    flow.point(Vec2{100.0f, 100.0f}, false);
    CHECK(flow.soundWaits());
    flow.point(Vec2{100.0f, 100.0f}, true);
    CHECK_FALSE(flow.soundWaits());
    CHECK(flow.soundMayStart());
    CHECK(flow.run().phase() == Phase::Title);
}

TEST_CASE("Where the sound needn't wait, as on Windows, it may start at "
          "once, and the first press lights the lamp") {
    Flow flow(8, kAllowsAll);
    CHECK_FALSE(flow.soundWaits());
    CHECK(flow.soundMayStart());
    flow.press(Command::Confirm);
    CHECK(flow.run().phase() == Phase::Lighting);
}

TEST_CASE("With the sound off in the save, nothing waits for it, so the "
          "first press lights the lamp, and the sound may start after it") {
    Save off;
    off.soundOff = true;
    Flow flow(8, kLikeABrowser);
    flow.useSave(off);
    CHECK_FALSE(flow.soundWaits());
    CHECK_FALSE(flow.soundMayStart());
    flow.press(Command::Confirm);
    CHECK(flow.run().phase() == Phase::Lighting);
    CHECK(flow.soundMayStart());
}

TEST_CASE("On every device, the dev screen's last line asks the app for "
          "the record, which a browser's hands over as a download") {
    for (const Device& device : {kAllowsAll, kLikeABrowser}) {
        CAPTURE(device.recordsDownload);
        Flow flow = playingOn(device);
        flow.press(Command::Dev);
        flow.press(Command::Up);
        REQUIRE(flow.dev().line == DevLine::Save);
        flow.press(Command::Confirm);
        CHECK(flow.saveWanted());
        // The app says how it went, by the name it gave the record.
        flow.recordSaved(flow.recordName());
        CHECK_FALSE(flow.saveWanted());
        CHECK(flow.dev().savedAs == flow.recordName());
        CHECK_FALSE(flow.dev().saveFailed);
    }
}

TEST_CASE("A minute away while a hidden page has paused the run runs no "
          "steps, and going on runs only the next frame's") {
    for (const Device& device : {kAllowsAll, kLikeABrowser}) {
        Flow flow = playingOn(device);
        const int64_t before = stepsRun(flow);
        // The page is hidden, and its next frame comes a minute later.
        flow.pauseIfPlaying();
        flow.advance(60 * kSecond, Steer{});
        CHECK(stepsRun(flow) == before);
        flow.press(Command::Pause);
        CHECK_FALSE(flow.paused());
        flow.advance(kFrame, Steer{});
        CHECK(stepsRun(flow) == before + 2);
    }
}

TEST_CASE("A hidden page shown again, with the run going on before the next "
          "frame, runs no steps for the time away") {
    for (const Device& device : {kAllowsAll, kLikeABrowser}) {
        Flow flow = playingOn(device);
        const int64_t before = stepsRun(flow);
        // Hidden, shown and P, all handed over before the frame that comes
        // a minute after the last.
        flow.pauseIfPlaying();
        flow.press(Command::Pause);
        CHECK_FALSE(flow.paused());
        flow.advance(60 * kSecond, Steer{});
        CHECK(stepsRun(flow) == before);
        flow.advance(kFrame, Steer{});
        CHECK(stepsRun(flow) == before + 2);
    }
}
