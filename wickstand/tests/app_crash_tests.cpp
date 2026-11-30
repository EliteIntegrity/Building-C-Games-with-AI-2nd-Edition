// Tests of the program's crash log and its log: an error the game didn't
// expect leaves a crash log in the saves folder, with the run's record to
// its last finished call and nothing of the error's own words, and the
// next start tells of it once, under a name of its own, never in place of
// another, making room when 999 are kept; a real fault, in a child
// process, leaves one whole and ends the game at once, with no dialog;
// and the program's log names the game's version from its first line, and
// says when the title is up. The program is run by calling its four
// callbacks under SDL's offscreen video and dummy audio drivers, as in
// app_tests.cpp. The crash log's text is tried in flow_crash_tests.cpp.
#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "app/crash.h"
#include "app_program.h"
#include "app_save_folder.h"
#include "flow/crash.h"
#include "look/words.h"
#include "rules/record.h"

// For the tests only: a frame or a press of the program, as main.cpp is
// built for them, first calls this, if it's set, so that a test can make
// an error the game didn't expect.
extern void (*wickstandTrial)();

namespace {

// Whether a throw can be caught on the device the tests are built for, as
// the build says: on Windows, but not in Node, where it ends the program.
constexpr bool kCatchesThrows = WICKSTAND_CATCHES_THROWS != 0;

// The lines the program logs through SDL while one of these is alive.
class LogLines {
public:
    // Starts gathering the lines SDL logs.
    LogLines() {
        SDL_GetLogOutputFunction(&before_, &beforeData_);
        SDL_SetLogOutputFunction(&LogLines::take, this);
    }

    // Puts SDL's log back as it was.
    ~LogLines() { SDL_SetLogOutputFunction(before_, beforeData_); }

    // Can't be copied, since SDL holds its address.
    LogLines(const LogLines&) = delete;
    // Can't be copied, since SDL holds its address.
    LogLines& operator=(const LogLines&) = delete;

    // Returns the lines logged so far, in order.
    const std::vector<std::string>& lines() const { return lines_; }

    // Says how many of the lines logged so far hold some words.
    int64_t holding(const std::string& words) const {
        return std::count_if(lines_.begin(), lines_.end(),
                             [&](const std::string& line) {
                                 return line.find(words) != line.npos;
                             });
    }

private:
    // Takes one line SDL logs.
    static void SDLCALL take(void* self, int, SDL_LogPriority,
                             const char* message) {
        static_cast<LogLines*>(self)->lines_.emplace_back(message);
    }

    SDL_LogOutputFunction before_ = nullptr;
    void* beforeData_ = nullptr;
    std::vector<std::string> lines_;
};

// Throws an error such as the game doesn't expect, whose words name places
// and names of the player's that no list could know: a folder outside the
// game's, a computer on the network, and a name in letters beyond ASCII.
void throwLost() {
    throw std::runtime_error("lost in D:/Projects/Secret Plans/deep, on "
                             "\\\\ANNS-PC\\share, by Zo\xc3\xab");
}

// Says whether a crash log holds any of the words throwLost throws.
bool holdsThrownWords(const std::string& log) {
    for (const char* words : {"lost in", "Secret", "ANNS-PC", "share",
                              "Zo\xc3\xab", "deep"}) {
        if (log.find(words) != std::string::npos) {
            return true;
        }
    }
    return false;
}

// Starts the program, lights its lamp, plays a second, and has the dev
// screen hand over the record so far, which it returns, the dev screen
// left up, holding the run.
Record handedOver(void** state, const SaveFolder& folder) {
    REQUIRE(startUnseen(state, folder, true) == SDL_APP_CONTINUE);
    lightTheLamp(*state, true);
    for (int frame = 0; frame < 60; ++frame) {
        REQUIRE(SDL_AppIterate(*state) == SDL_APP_CONTINUE);
    }
    pressAndRun(*state, SDL_SCANCODE_F1);
    pressAndRun(*state, SDL_SCANCODE_UP);
    pressAndRun(*state, SDL_SCANCODE_RETURN);
    const std::vector<std::string> records = recordsIn(folder);
    REQUIRE(records.size() == 1u);
    const std::optional<Record> held = readRecord(folder.read(records[0]));
    REQUIRE(held.has_value());
    return *held;
}

// Checks the crash log a session left: whole, saying the error was
// unexpected, during what the game was doing, with none of the error's
// own words, and holding a record.
void checkCrashLog(const SaveFolder& folder, const Record& record,
                   const char* during) {
    REQUIRE(folder.holds(kCrashFile));
    const std::string log = folder.read(kCrashFile);
    CAPTURE(log);
    CHECK(log.starts_with(std::string(kCrashHeading) + "\n"));
    CHECK(log.find(std::string("\nversion ") + kGameVersion + "\n") !=
          log.npos);
    CHECK(log.find(std::string("\nduring ") + during + "\n") != log.npos);
    CHECK(log.find("\nerror an unexpected error\n") != log.npos);
    CHECK_FALSE(holdsThrownWords(log));
    CHECK(crashLogWhole(log));
    const std::optional<Record> kept = recordInCrashLog(log);
    REQUIRE(kept.has_value());
    CHECK(*kept == record);
}

} // namespace

TEST_CASE("An error the game didn't expect leaves a crash log in the saves "
          "folder, with the run's record so far and none of the error's "
          "words" *
          doctest::skip(!kCatchesThrows)) {
    SaveFolder folder("crash");
    void* state = nullptr;
    const Record held = handedOver(&state, folder);
    // The next frame meets an error, and the program stops.
    wickstandTrial = &throwLost;
    CHECK(SDL_AppIterate(state) == SDL_APP_FAILURE);
    wickstandTrial = nullptr;
    SDL_AppQuit(state, SDL_APP_FAILURE);
    SDL_Quit();
    checkCrashLog(folder, held, "a frame");
    // Only the whole log is left, under its name.
    int files = 0;
    for (const auto& entry :
         std::filesystem::directory_iterator(folder.file(""))) {
        files += entry.path().extension() == ".part" ? 1 : 0;
    }
    CHECK(files == 0);
}

TEST_CASE("An error during a press keeps every call that finished before "
          "it in the crash log's record" *
          doctest::skip(!kCatchesThrows)) {
    SaveFolder folder("crash-press");
    void* state = nullptr;
    const Record held = handedOver(&state, folder);
    wickstandTrial = &throwLost;
    SDL_Event key = keyDown(SDL_SCANCODE_DOWN);
    CHECK(SDL_AppEvent(state, &key) == SDL_APP_FAILURE);
    wickstandTrial = nullptr;
    SDL_AppQuit(state, SDL_APP_FAILURE);
    SDL_Quit();
    checkCrashLog(folder, held, "a press");
}

TEST_CASE("The next start tells of a crash log once, under a name of its "
          "own beside the others, never in place of one") {
    SaveFolder folder("crash-told");
    const std::string newest =
        writeCrashLog(Record{}, "a frame", kUnexpectedError);
    folder.write(kCrashFile, newest);
    folder.write("crash-1.txt", "an older one\n");
    // One left whole under its own name, as when crash.txt was taken, is
    // kept beside the others too, and one cut short is left as it is.
    Record other;
    other.seed = 8;
    const std::string left =
        writeCrashLog(other, "a press", kUnexpectedError);
    folder.write("crash-41.part", left);
    folder.write("crash-42.part", left.substr(0, 40));
    void* state = nullptr;
    {
        LogLines log;
        SDL_AppResult started = startUnseen(&state, folder);
        REQUIRE(started == SDL_APP_CONTINUE);
        CHECK(log.holding("crash-2.txt") == 1);
        // SDL's log names it in full.
        CHECK(log.holding("Its crash log is " + folder.name()) == 1);
        SDL_AppQuit(state, started);
        SDL_Quit();
    }
    CHECK_FALSE(folder.holds(kCrashFile));
    CHECK(folder.read("crash-1.txt") == "an older one\n");
    CHECK(folder.read("crash-2.txt") == newest);
    CHECK(folder.read("crash-3.txt") == left);
    CHECK_FALSE(folder.holds("crash-41.part"));
    CHECK(folder.holds("crash-42.part"));
    {
        LogLines log;
        SDL_AppResult started = startUnseen(&state, folder);
        REQUIRE(started == SDL_APP_CONTINUE);
        CHECK(log.holding("crash-") == 0);
        SDL_AppQuit(state, started);
        SDL_Quit();
    }
}

TEST_CASE("When 999 crash logs are kept, the oldest goes to make room") {
    SaveFolder folder("crash-full");
    for (int number = 1; number <= kMostCrashLogs; ++number) {
        folder.write("crash-" + std::to_string(number) + ".txt", "old\n");
    }
    const std::filesystem::path oldest = folder.file("crash-7.txt");
    const auto now = std::filesystem::last_write_time(oldest);
    std::filesystem::last_write_time(oldest, now - std::chrono::hours(1));
    const std::string newest =
        writeCrashLog(Record{}, "a frame", kUnexpectedError);
    folder.write(kCrashFile, newest);
    CHECK(crashToTell(folder.name(), nullptr) == "crash-7.txt");
    CHECK(folder.read("crash-7.txt") == newest);
    CHECK_FALSE(folder.holds(kCrashFile));
    CHECK(crashToTell(folder.name(), nullptr).empty());
}

TEST_CASE("The title names the saves folder as the player can find it") {
    const std::string appData = "C:\\Users\\Ann\\AppData\\Roaming";
    CHECK(folderShown("C:\\Users\\Ann\\AppData\\Roaming\\Wickstand\\"
                      "Wickstand\\",
                      appData) == "%APPDATA%/Wickstand/Wickstand/");
    CHECK(folderShown("c:/users/ann/appdata/roaming/Wickstand/Wickstand",
                      appData) == "%APPDATA%/Wickstand/Wickstand/");
    CHECK(folderShown("D:\\Saves\\Wickstand", appData) ==
          "D:/Saves/Wickstand/");
    CHECK(folderShown("/libsdl/Wickstand/Wickstand/", "") ==
          "/libsdl/Wickstand/Wickstand/");
}

TEST_CASE("The program's log begins with the game's name and version, and "
          "says once that it drew its title") {
    SaveFolder folder("log");
    void* state = nullptr;
    LogLines log;
    SDL_AppResult started = startUnseen(&state, folder);
    REQUIRE(started == SDL_APP_CONTINUE);
    for (int frame = 0; frame < 3; ++frame) {
        CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
    }
    const std::string named = std::string(kGameName) + " " + kGameVersion;
    REQUIRE_FALSE(log.lines().empty());
    CHECK(log.lines().front() == named + " starts");
    CHECK(log.holding(named + " drew its title") == 1);
    SDL_AppQuit(state, started);
    SDL_Quit();
}
