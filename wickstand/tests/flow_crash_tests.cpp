// Tests of the crash log's text, from flow/crash.h: what the game writes
// in the saves folder when an error it didn't expect ends it, which names
// the game's version and the run's seed, holds the run's record to its
// last finished call, made ready while the game is well, says what went
// wrong only in the game's own phrases, and ends with a line that says
// it's whole, without which no record is read back from it. The program
// leaving one is tried in app_crash_tests.cpp.
#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <vector>

#include "flow/crash.h"
#include "flow/device.h"
#include "flow/flow.h"
#include "flow_scripts.h"
#include "rules/record.h"
#include "rules/run.h"

namespace {

// Returns a run of seed 7, lit, that has taken a number of steps walking
// right, and then a number walking down.
Run walked(int32_t right, int32_t down) {
    Run run(7);
    run.light();
    for (int32_t i = 0; i < right; ++i) {
        run.step(Steer{100, 0});
    }
    for (int32_t i = 0; i < down; ++i) {
        run.step(Steer{0, 100});
    }
    return run;
}

// Says whether some text holds a line, whole.
bool holdsLine(const std::string& text, const std::string& line) {
    return ("\n" + text).find("\n" + line + "\n") != std::string::npos;
}

// Returns the text a ready log hands out for an error in a frame.
std::string handedOut(ReadyLog& log) {
    LogPiece pieces[kLogPieces];
    const size_t count = log.handOut("a frame", kUnexpectedError, "", pieces);
    std::string text;
    for (size_t i = 0; i < count; ++i) {
        text.append(pieces[i].text, pieces[i].size);
    }
    return text;
}

} // namespace

TEST_CASE("A crash log names the game's version and the run's seed, and "
          "holds the run's record so far, which reads back whole") {
    const Run run = walked(240, 120);
    const std::string log =
        writeCrashLog(run.record(), "a frame", kUnexpectedError);
    CHECK(log.starts_with(std::string(kCrashHeading) + "\n"));
    CHECK(holdsLine(log, std::string("version ") + kGameVersion));
    CHECK(holdsLine(log, "seed 7"));
    CHECK(holdsLine(log, "steps 360"));
    CHECK(holdsLine(log, "calls 3"));
    CHECK(holdsLine(log, "during a frame"));
    CHECK(holdsLine(log, "error an unexpected error"));
    // Its record is the record's own text, and its last line says it's
    // whole.
    CHECK(log.find("\n\n" + writeRecord(run.record()) + kCrashWhole +
                   "\n") != std::string::npos);
    CHECK(log.ends_with(std::string("\n") + kCrashWhole + "\n"));
    const std::optional<Record> record = recordInCrashLog(log);
    REQUIRE(record.has_value());
    CHECK(*record == run.record());
    const std::optional<Run> again = replay(*record);
    REQUIRE(again.has_value());
    CHECK(again->fingerprint() == run.fingerprint());
}

TEST_CASE("A crash log made ready after each finished call holds the "
          "record to its last finished call, never one an error came in") {
    // Followed after every call, step by step, it's what the record as a
    // whole makes, rows folded and all.
    ReadyLog log;
    Run run(7);
    log.follow(run.record());
    run.light();
    log.follow(run.record());
    for (int32_t i = 0; i < 120; ++i) {
        run.step(Steer{static_cast<int8_t>(i < 60 ? 100 : -40), 0});
        log.follow(run.record());
    }
    const Record finished = run.record();
    // A step the record has noted, as the run notes each call before
    // making it, but which never finished, as when an error came in it, is
    // left out, and so is a call that never reached the record.
    run.step(Steer{-40, 0});
    run.step(Steer{0, 0});
    const std::string text = handedOut(log);
    CHECK(text == writeCrashLog(finished, "a frame", kUnexpectedError));
    CHECK(holdsLine(text, "steps 120"));
    const std::optional<Record> kept = recordInCrashLog(text);
    REQUIRE(kept.has_value());
    CHECK(*kept == finished);
    const std::optional<Run> again = replay(*kept);
    REQUIRE(again.has_value());
    CHECK(again->fingerprint() == replay(finished)->fingerprint());
    // Once handed out, it never changes, whatever it's asked to follow.
    log.follow(run.record());
    CHECK(handedOut(log) == text);
    // A ready log that has followed nothing hands out nothing.
    ReadyLog none;
    LogPiece pieces[kLogPieces];
    CHECK(none.handOut("a frame", kUnexpectedError, "", pieces) == 0u);
}

TEST_CASE("A crash log says what went wrong only in the game's own "
          "phrases") {
    const std::string fault = writeCrashLog(
        walked(12, 0).record(), "a frame", kFaultError,
        ", code 0xc0000005, 0x1a2b into the game's program");
    CHECK(holdsLine(fault, "error a fault, code 0xc0000005, 0x1a2b into the "
                           "game's program"));
    CHECK(holdsLine(writeCrashLog(Record{}, "a press", kTerminateError),
                    std::string("error ") + kTerminateError));
}

TEST_CASE("Only a whole crash log gives its record back") {
    const Run run = walked(240, 30);
    const std::string log =
        writeCrashLog(run.record(), "a frame", kUnexpectedError);
    REQUIRE(recordInCrashLog(log).has_value());
    // Cut short anywhere, between its lines or inside one, such as in the
    // last step's count, it gives nothing back.
    int whole = 0;
    for (size_t cut = 0; cut < log.size() - 1; ++cut) {
        whole += recordInCrashLog(log.substr(0, cut)).has_value() ? 1 : 0;
    }
    CHECK(whole == 0);
    CHECK_FALSE(crashLogWhole(log.substr(0, log.find("step 0 100 30") + 12)));
    CHECK(crashLogWhole(log));
    // A record on its own isn't a crash log, and nor is a log whose own
    // lines disagree with its record.
    CHECK_FALSE(recordInCrashLog(writeRecord(run.record())).has_value());
    std::string wrong = log;
    wrong.replace(wrong.find("steps 270"), 9, "steps 269");
    CHECK_FALSE(recordInCrashLog(wrong).has_value());
    std::string extra = log;
    extra.insert(extra.rfind(kCrashWhole), "dance 3\n");
    CHECK_FALSE(recordInCrashLog(extra).has_value());
}

TEST_CASE("The flow keeps the crash log ready after every call it makes on "
          "the run, cards and new runs too") {
    Flow flow = cardsUp(7);
    ReadyLog log;
    flow.keepLogReady(&log);
    // Once the cards take presses, a card taken is in the log at once,
    // before the flow's own work after it.
    flow.advance(kCardsWait, Steer{});
    flow.press(Command::Card2);
    REQUIRE(lastChose(flow, 1));
    CHECK(recordInCrashLog(handedOut(log)) == flow.run().record());
    // A run played to its end, and a new run begun, each are followed.
    Flow fell(7, kAllowsAll, quickFall());
    ReadyLog fellLog;
    fell.keepLogReady(&fellLog);
    fell.press(Command::Confirm);
    playUntilEnded(fell);
    waitFor(fell, kFellResults + 2 * kSecond);
    REQUIRE(fell.canGoAgain());
    fell.press(Command::Confirm);
    REQUIRE(fell.run().phase() == Phase::Lighting);
    const std::optional<Record> again = recordInCrashLog(handedOut(fellLog));
    REQUIRE(again.has_value());
    CHECK(*again == fell.run().record());
}

TEST_CASE("The flow keeps where the last session's crash log is, for the "
          "title to say") {
    Flow flow(7, Device{});
    CHECK(flow.crashTold().empty());
    flow.tellCrash("%APPDATA%/Wickstand/Wickstand/crash-1.txt");
    CHECK(flow.crashTold() == "%APPDATA%/Wickstand/Wickstand/crash-1.txt");
}
