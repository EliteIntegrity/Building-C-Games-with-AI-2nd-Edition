// Tests of the replay tool, tools/replay.cpp, which is built beside the
// tests: it replays a record of this version, and the record a crash log
// holds, to the moment before its error, tallies one or several with
// --tally, and refuses one of another version, older or newer, saying
// why. The records it's given are written
// to a folder of the test's own under the temp folder, and cleared away.
// They start the tool as a program of its own, so they apply only where
// one program can start another, which in a browser, or in Node, it can't.
//
// One record is kept as it was made under an older version, in
// tests/old_records, to show that a real one is refused, not replayed
// under rules it wasn't made with.
#include <doctest/doctest.h>

#include <SDL3/SDL.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "app_save_folder.h"
#include "flow/crash.h"
#include "rules/record.h"
#include "rules/run.h"
#include "tally.h"

namespace {

// Whether one program can start another on the device the tests are built
// for, as the build says, in WICKSTAND_STARTS_PROGRAMS: on Windows, but not
// in a browser or in Node, where SDL has no process functions at all.
constexpr bool kStartsPrograms = WICKSTAND_STARTS_PROGRAMS != 0;

// What the replay tool prints and the code it ends with.
struct Replayed {
    std::string printed;  // all it printed, its errors too
    int ended = -1;       // the code it ended with, or -1 if it didn't run
};

#if WICKSTAND_STARTS_PROGRAMS
// Returns the replay tool's path, beside the tests in the build's folder.
std::string replayTool() {
    const char* base = SDL_GetBasePath();
#ifdef _WIN32
    const char* name = "replay.exe";
#else
    const char* name = "replay";
#endif
    return base ? std::string(base) + name : std::string(name);
}

// Runs the replay tool with some words after its name, and returns what it
// printed and the code it ended with.
Replayed runTool(const std::vector<std::string>& words) {
    const std::string tool = replayTool();
    std::vector<const char*> line = {tool.c_str()};
    for (const std::string& word : words) {
        line.push_back(word.c_str());
    }
    line.push_back(nullptr);
    SDL_PropertiesID properties = SDL_CreateProperties();
    SDL_SetPointerProperty(properties, SDL_PROP_PROCESS_CREATE_ARGS_POINTER,
                           line.data());
    SDL_SetNumberProperty(properties, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER,
                          SDL_PROCESS_STDIO_APP);
    SDL_SetBooleanProperty(properties,
                           SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN,
                           true);
    SDL_Process* process = SDL_CreateProcessWithProperties(properties);
    SDL_DestroyProperties(properties);
    Replayed replayed;
    if (!process) {
        replayed.printed = SDL_GetError();
        return replayed;
    }
    size_t size = 0;
    void* printed = SDL_ReadProcess(process, &size, &replayed.ended);
    if (printed) {
        replayed.printed.assign(static_cast<const char*>(printed), size);
        SDL_free(printed);
    }
    SDL_DestroyProcess(process);
    return replayed;
}

// Runs the replay tool on a record, with --seconds first if asked, and
// returns what it printed and the code it ended with.
Replayed replayWithTool(const std::string& record, bool everySecond) {
    if (everySecond) {
        return runTool({"--seconds", record});
    }
    return runTool({record});
}
#else
// Says that the replay tool couldn't run, where no program can start
// another, so that SDL's process functions, which aren't there, are never
// called, nor built into the tests.
Replayed replayWithTool(const std::string&, bool) {
    return {"no program can start another here", -1};
}

// Says that the replay tool couldn't run, as replayWithTool does.
Replayed runTool(const std::vector<std::string>&) {
    return {"no program can start another here", -1};
}
#endif

// Returns the record of a short run: its lamp lit, and two seconds of
// walking.
Record shortRun() {
    Run run(7);
    run.light();
    for (int32_t step = 0; step < 2 * kStepsPerSecond; ++step) {
        run.step(Steer{100, 0});
    }
    return run.record();
}

} // namespace

TEST_CASE("The replay tool replays a record of this version" *
          doctest::skip(!kStartsPrograms)) {
    SaveFolder folder("replay-ours");
    folder.write("ours.txt", writeRecord(shortRun()));
    const std::string record = folder.name() + "/ours.txt";
    Replayed alone = replayWithTool(record, false);
    CHECK(alone.ended == 0);
    CAPTURE(alone.printed);
    CHECK(alone.printed.size() >= 16u);

    Replayed everySecond = replayWithTool(record, true);
    CHECK(everySecond.ended == 0);
    CHECK(everySecond.printed.find("end step 240") != std::string::npos);
}

TEST_CASE("The replay tool replays the record a crash log holds, to its "
          "last finished call, and refuses one cut short" *
          doctest::skip(!kStartsPrograms)) {
    SaveFolder folder("replay-crash");
    const std::string text =
        writeCrashLog(shortRun(), "a frame", kUnexpectedError);
    folder.write("crash-1.txt", text);
    const std::string log = folder.name() + "/crash-1.txt";
    const std::optional<Run> before = replay(shortRun());
    REQUIRE(before.has_value());
    char fingerprint[24];
    std::snprintf(fingerprint, sizeof fingerprint, "%016llx",
                  static_cast<unsigned long long>(before->fingerprint()));
    Replayed alone = replayWithTool(log, false);
    CAPTURE(alone.printed);
    CHECK(alone.ended == 0);
    // It prints the fingerprint alone, on a line of its own.
    CHECK(alone.printed.substr(0, 16) == fingerprint);
    CHECK(alone.printed.size() <= 18u);
    Replayed everySecond = replayWithTool(log, true);
    CHECK(everySecond.ended == 0);
    CHECK(everySecond.printed.find("end step 240") != std::string::npos);
    // Cut short anywhere, even after its record, it's refused, saying so.
    for (size_t cut : {text.size() - 2, text.find("step 100 0") + 12}) {
        folder.write("crash-2.txt", text.substr(0, cut));
        const Replayed refused =
            replayWithTool(folder.name() + "/crash-2.txt", false);
        CAPTURE(refused.printed);
        CHECK(refused.ended == 1);
        CHECK(refused.printed.find("cut short") != std::string::npos);
    }
}

TEST_CASE("The replay tool refuses a record of another version, saying "
          "why, older or newer" *
          doctest::skip(!kStartsPrograms)) {
    SaveFolder folder("replay-theirs");
    for (const char* version : {"0.3.0", "0.5.1", "1.0.0"}) {
        Record record = shortRun();
        record.version = version;
        folder.write("theirs.txt", writeRecord(record));
        const std::string path = folder.name() + "/theirs.txt";
        const std::string why =
            " is a record of version " + std::string(version) +
            ", but this is version " + kGameVersion +
            ", and a record replays only on its own";
        for (bool everySecond : {false, true}) {
            CAPTURE(std::string(version));
            CAPTURE(everySecond);
            Replayed replayed = replayWithTool(path, everySecond);
            CAPTURE(replayed.printed);
            CHECK(replayed.ended == 1);
            // It says which record, and why, and prints no fingerprint.
            CHECK(replayed.printed.find("replay: ") == 0);
            CHECK(replayed.printed.find("theirs.txt" + why) !=
                  std::string::npos);
            CHECK(replayed.printed.find("step ") == std::string::npos);
        }
    }
}

TEST_CASE("The replay tool refuses a record made under version 0.4.0, kept "
          "as it was made, rather than replay it under rules it wasn't made "
          "with" *
          doctest::skip(!kStartsPrograms)) {
    const std::filesystem::path path =
        std::filesystem::path(__FILE__).parent_path() / "old_records" /
        "skip_to_the_first_ring-0.4.0.txt";
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    REQUIRE(text.str().find("\nversion 0.4.0\n") != std::string::npos);
    const std::string why = " is a record of version 0.4.0, but this is "
                            "version " +
                            std::string(kGameVersion) +
                            ", and a record replays only on its own";
    for (bool everySecond : {false, true}) {
        CAPTURE(everySecond);
        Replayed replayed = replayWithTool(path.string(), everySecond);
        CAPTURE(replayed.printed);
        CHECK(replayed.ended == 1);
        CHECK(replayed.printed.find(why) != std::string::npos);
        CHECK(replayed.printed.find("step ") == std::string::npos);
    }
}

TEST_CASE("The replay tool tallies records with --tally, one by one and "
          "all together, as tallyText writes them" *
          doctest::skip(!kStartsPrograms)) {
    const std::filesystem::path records =
        std::filesystem::path(__FILE__).parent_path() / "records";
    const std::string still = (records / "stand_still.txt").string();
    const std::string wander = (records / "wander.txt").string();
    std::vector<RecordTally> tallies;
    for (const std::string& path : {still, wander}) {
        std::ifstream file(path, std::ios::binary);
        std::ostringstream text;
        text << file.rdbuf();
        std::optional<Record> record = readRecord(text.str());
        REQUIRE(record.has_value());
        tallies.push_back(tallyOf(*record));
    }
    Replayed one = runTool({"--tally", still});
    // Windows's console writes each new line as two characters.
    std::erase(one.printed, '\r');
    CAPTURE(one.printed);
    CHECK(one.ended == 0);
    CHECK(one.printed == tallyText({tallies[0]}));
    Replayed both = runTool({"--tally", still, wander});
    std::erase(both.printed, '\r');
    CAPTURE(both.printed);
    CHECK(both.ended == 0);
    CHECK(both.printed == tallyText(tallies));
    CHECK(both.printed.find("all 2: ") != std::string::npos);
}

TEST_CASE("The replay tool's tally refuses a record of another version, or "
          "none at all, saying why" *
          doctest::skip(!kStartsPrograms)) {
    SaveFolder folder("replay-tally");
    Record record = shortRun();
    record.version = "0.4.0";
    folder.write("theirs.txt", writeRecord(record));
    Replayed theirs = runTool({"--tally", folder.name() + "/theirs.txt"});
    CAPTURE(theirs.printed);
    CHECK(theirs.ended == 1);
    CHECK(theirs.printed.find("theirs.txt is a record of version 0.4.0") !=
          std::string::npos);
    Replayed none = runTool({"--tally"});
    CHECK(none.ended == 1);
}
