// Tests of the save: its text, which names the game's version, read back
// from this version, an older one, a newer one or damage; one session's
// changes merged onto a save another wrote; and the flow keeping it, as a
// run that ends sets a new best or adds a win, and as M turns the sound off
// and on. They share the helpers in flow_scripts.h with the flow's other
// tests.
#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "flow/save.h"
#include "flow_scripts.h"
#include "rules/record.h"

namespace {

// Returns a save's text of a version, with the lines that follow it.
std::string saveText(const std::string& version, const std::string& lines) {
    return "wickstand save\nversion " + version + "\n" + lines;
}

// Returns the whole seconds a flow's run lasted, as the save keeps them.
int32_t lasted(const Flow& flow) {
    return flow.run().world().clock / kStepsPerSecond;
}

} // namespace

TEST_CASE("A save is a few lines of text that name the game's version, "
          "and it reads back as it was") {
    Save save;
    save.bestSeconds = 247;
    save.runsWon = 3;
    save.soundOff = true;
    const std::string text = writeSave(save);
    CHECK(text == saveText(kGameVersion, "best 247\nwon 3\nsound off\n"));
    SaveReading reading = readSave(text);
    CHECK(reading.kind == SaveKind::Current);
    CHECK(reading.save == save);
    CHECK(reading.version == std::string(kGameVersion));
    CHECK(reading.dropped == 0);

    // A fresh save has the sound on, and Windows's line endings, blank
    // lines and spaces at the ends of lines read the same.
    CHECK(writeSave(Save{}) ==
          saveText(kGameVersion, "best 0\nwon 0\nsound on\n"));
    const std::string windows = "wickstand save\r\n\r\nversion " +
                                std::string(kGameVersion) +
                                " \r\nbest 247\r\nwon  3\r\nsound off";
    reading = readSave(windows);
    CHECK(reading.kind == SaveKind::Current);
    CHECK(reading.save == save);
}

TEST_CASE("A save from an older version is still read, keeping what it "
          "can") {
    // Its lines in any order, with one this version doesn't know, one it
    // can't make sense of, and one twice, which are dropped.
    SaveReading reading = readSave(saveText(
        "0.3.9", "won 2\nfalls 14\nbest 312\nsound loud\nwon 5\n"));
    CHECK(reading.kind == SaveKind::Older);
    CHECK(reading.version == "0.3.9");
    CHECK(reading.save.bestSeconds == 312);
    CHECK(reading.save.runsWon == 2);
    CHECK_FALSE(reading.save.soundOff);
    CHECK(reading.dropped == 3);

    // What an older save lacks is kept as a fresh save has it.
    reading = readSave(saveText("0.1.0", "sound off\n"));
    CHECK(reading.kind == SaveKind::Older);
    CHECK(reading.save.bestSeconds == 0);
    CHECK(reading.save.runsWon == 0);
    CHECK(reading.save.soundOff);
    CHECK(reading.dropped == 0);

    // Versions are compared number by number, not as text.
    CHECK(readSave(saveText("0.3.10", "")).kind == SaveKind::Older);
}

TEST_CASE("A save from a newer version isn't read") {
    for (const char* version : {"0.6.1", "0.7.0", "0.10.0", "1.0.0"}) {
        CAPTURE(std::string(version));
        SaveReading reading = readSave(
            saveText(version, "best 500\nwon 9\nsound off\nlives 3\n"));
        CHECK(reading.kind == SaveKind::Newer);
        CHECK(reading.version == std::string(version));
        CHECK(reading.save == Save{});
    }
}

TEST_CASE("A damaged save isn't read, and says what's wrong with it") {
    const std::string ours = kGameVersion;
    const std::vector<std::string> texts = {
        "",
        "\n\n",
        "This is a note, not a save.\n",
        "wickstand record\nversion " + ours + "\nseed 7\n",
        "wickstand save\n",
        "wickstand save\nbest 10\n",
        "wickstand save\nversion 0.4\n",
        "wickstand save\nversion 0.4.0.1\n",
        "wickstand save\nversion 0.x.0\n",
        "wickstand save\nversion -1.0.0\n",
        "wickstand save\nversion\n",
        "wickstand save\nversion " + ours + " beta\n",
        saveText(ours, "best 10\nwon 1\n"),
        saveText(ours, "best 10\nwon 1\nsound off\nfalls 3\n"),
        saveText(ours, "best -10\nwon 1\nsound off\n"),
        saveText(ours, "best 10s\nwon 1\nsound off\n"),
        saveText(ours, "best 99999999999\nwon 1\nsound off\n"),
        saveText(ours, "best 10\nwon 1 2\nsound off\n"),
        saveText(ours, "best 10\nwon 1\nsound\n"),
        saveText(ours, "best 10\nwon 1\nwon 1\nsound off\n"),
    };
    for (const std::string& text : texts) {
        CAPTURE(text);
        SaveReading reading = readSave(text);
        CHECK(reading.kind == SaveKind::Damaged);
        CHECK(reading.save == Save{});
        CHECK_FALSE(reading.why.empty());
    }
    // It names the line that's wrong, counting from the first.
    CHECK(readSave(saveText(ours, "best 10\nwon x\nsound on\n")).why ==
          "line 4 isn't one this version writes");
}

TEST_CASE("One session's changes merged onto a save another wrote keep the "
          "higher best, every win, and the sound as last set") {
    Save before;
    before.bestSeconds = 100;
    before.runsWon = 1;
    Save stored = before;
    stored.bestSeconds = 300;
    stored.runsWon = 4;
    stored.soundOff = true;
    // Nothing changed here leaves what the other wrote.
    CHECK(mergeSave(stored, before, before) == stored);
    // A best that's lower than the other's, and two wins.
    Save now = before;
    now.bestSeconds = 200;
    now.runsWon = 3;
    Save merged = mergeSave(stored, before, now);
    CHECK(merged.bestSeconds == 300);
    CHECK(merged.runsWon == 6);
    CHECK(merged.soundOff);
    // A higher best wins too.
    now.bestSeconds = 400;
    CHECK(mergeSave(stored, before, now).bestSeconds == 400);
    // The sound is as the other left it, unless it was changed here.
    stored.soundOff = false;
    CHECK_FALSE(mergeSave(stored, before, now).soundOff);
    now.soundOff = true;
    CHECK(mergeSave(stored, before, now).soundOff);
}

TEST_CASE("A run that ends sets a new best, which only a longer run "
          "beats") {
    Flow flow(5, true, quickFall());
    CHECK_FALSE(flow.saveChanged());
    flow.press(Command::Confirm);
    playUntilEnded(flow);
    REQUIRE(lasted(flow) > 0);
    CHECK(flow.newBest());
    CHECK(flow.save().bestSeconds == lasted(flow));
    CHECK(flow.save().runsWon == 0);
    CHECK(flow.saveChanged());
    flow.saveWritten();
    CHECK_FALSE(flow.saveChanged());

    // The end is tallied once, however long the results are up.
    for (int32_t frame = 0; frame < 60 * 5; ++frame) {
        flow.advance(kFrame, Steer{});
    }
    CHECK_FALSE(flow.saveChanged());

    // A run that lasts only as long as the best is no new best.
    Flow again(5, true, quickFall());
    Save save;
    save.bestSeconds = flow.save().bestSeconds;
    again.useSave(save);
    CHECK_FALSE(again.saveChanged());
    again.press(Command::Confirm);
    playUntilEnded(again);
    CHECK_FALSE(again.newBest());
    CHECK_FALSE(again.saveChanged());
    CHECK(again.save() == save);

    // The next run starts with no new best of its own, once Enter has
    // skipped ahead to the results and gone again.
    flow.advance(kSecond, Steer{});
    flow.press(Command::Confirm);
    flow.press(Command::Confirm);
    CHECK_FALSE(flow.newBest());
}

TEST_CASE("A won run adds one to the runs won, and the time to the best") {
    Flow flow(5, true, quickWin());
    Save save;
    save.runsWon = 4;
    save.bestSeconds = 1;
    save.soundOff = true;
    flow.useSave(save);
    flow.press(Command::Confirm);
    playUntilEnded(flow);
    REQUIRE(flow.run().phase() == Phase::Won);
    CHECK(flow.save().runsWon == 5);
    CHECK(flow.save().bestSeconds == 2);
    CHECK(flow.newBest());
    CHECK(flow.save().soundOff);
    CHECK(flow.saveChanged());
}

TEST_CASE("M turns the sound off and on, on any screen, noting it, and the "
          "save keeps it") {
    Flow flow(5, true);
    flow.press(Command::Mute);
    // M is no key to light the lamp with.
    CHECK(flow.run().phase() == Phase::Title);
    CHECK(flow.save().soundOff);
    CHECK(flow.saveChanged());
    flow.advance(kFrame, Steer{});
    CHECK(flow.moments() == std::vector<Moment>{Moment::SoundOff});
    flow.saveWritten();

    flow.press(Command::Confirm);
    flow.press(Command::Mute);
    flow.advance(kFrame, Steer{});
    CHECK_FALSE(flow.save().soundOff);
    CHECK(flow.saveChanged());
    CHECK(flow.moments() == std::vector<Moment>{Moment::SoundOn});

    // On the pause screen, M leaves it up.
    flow.press(Command::Pause);
    flow.press(Command::Mute);
    CHECK(flow.paused());
    CHECK(flow.save().soundOff);

    // While the cards are up, M takes no card.
    Flow cards = cardsUp(5);
    cards.advance(kCardsWait, Steer{});
    cards.press(Command::Mute);
    CHECK(cards.choosing());
    CHECK(cards.save().soundOff);

    // While the dev screen is up, every press goes to it, M too.
    Flow dev(5, true);
    dev.press(Command::Dev);
    dev.press(Command::Mute);
    CHECK_FALSE(dev.save().soundOff);
    CHECK_FALSE(dev.saveChanged());
}
