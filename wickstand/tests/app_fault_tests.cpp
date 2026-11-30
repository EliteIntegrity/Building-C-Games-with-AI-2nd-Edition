// Tests of a real fault, which no code can catch as an error: each starts
// the test program again as a child process, given --fault-child, which
// plays the game, as main.cpp is built for the tests, with the game's own
// fault filter, and then faults, on the game's thread or another, or ends
// by std::terminate. The child must end within a few seconds, so no dialog
// of Windows' held it, and leave its crash log whole, with the run's
// record, where its saves folder can be written. They apply only where one
// program can start another, and a fault reaches the game's own filter.
#include <doctest/doctest.h>

#include <SDL3/SDL.h>

#include <exception>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

#include "app/crash.h"
#include "app_program.h"
#include "app_save_folder.h"
#include "flow/crash.h"
#include "rules/record.h"

// For the tests only: a frame of the program, as main.cpp is built for
// them, first calls this, if it's set; and the program catches faults
// only when asked to, as the child process does.
extern void (*wickstandTrial)();
extern bool wickstandCatchesFaults;

namespace {

// Whether a fault in a child process reaches the game's own filter: where
// one program can start another, but not under AddressSanitizer, which
// takes every fault for itself, as windows-asan builds the tests.
#if defined(__SANITIZE_ADDRESS__)
constexpr bool kFaultsReachTheGame = false;
#else
constexpr bool kFaultsReachTheGame = WICKSTAND_STARTS_PROGRAMS != 0;
#endif


// Writes to memory that isn't the program's, which faults.
void writeNowhere() {
    int* volatile nowhere = nullptr;
    *nowhere = 1;
}

// Faults on a thread of its own, as on the sound's.
void faultElsewhere() {
    std::thread other(&writeNowhere);
    other.join();
}

// Ends the program by std::terminate.
void terminateNow() { std::terminate(); }

// How a child process ended: the code, whether it ended in time, and its
// crash log, if it left one.
struct Ended {
    bool inTime = false;
    int code = 0;
    std::optional<std::string> log;
};

// Starts the test program again as a child that faults as a kind names,
// with its save in a folder, waits for it to end, for a few seconds at
// most, and returns how it ended.
Ended faultInChild(const std::string& kind, const std::string& folder,
                   const SaveFolder& logs) {
    Ended ended;
#if WICKSTAND_STARTS_PROGRAMS
    // The longest a child may take to fault and end, in milliseconds.
    constexpr Uint64 kMostWait = 10'000;
    const char* base = SDL_GetBasePath();
    const std::string program = std::string(base ? base : "") + "tests.exe";
    const char* line[] = {program.c_str(), "--fault-child", kind.c_str(),
                          folder.c_str(), nullptr};
    SDL_Process* child = SDL_CreateProcess(line, false);
    REQUIRE(child != nullptr);
    const Uint64 began = SDL_GetTicks();
    while (!SDL_WaitProcess(child, false, &ended.code)) {
        if (SDL_GetTicks() - began > kMostWait) {
            SDL_KillProcess(child, true);
            SDL_WaitProcess(child, true, &ended.code);
            SDL_DestroyProcess(child);
            return ended;
        }
        SDL_Delay(20);
    }
    SDL_DestroyProcess(child);
    ended.inTime = true;
    if (logs.holds(kCrashFile)) {
        ended.log = logs.read(kCrashFile);
    }
#else
    // Where one program can't start another, the tests are skipped.
    (void)kind;
    (void)folder;
    (void)logs;
#endif
    return ended;
}

// Checks a child that faulted ended in time, by the fault, leaving its
// crash log whole, with what went wrong and a record of the run.
void checkFaulted(const Ended& ended, const std::string& error) {
    CHECK(ended.inTime);
    CHECK(ended.code != 0);
    REQUIRE(ended.log.has_value());
    const std::string& log = *ended.log;
    CAPTURE(log);
    CHECK(crashLogWhole(log));
    CHECK(log.find("\nduring a frame\n") != std::string::npos);
    CHECK(log.find("\nerror " + error) != std::string::npos);
    const std::optional<Record> record = recordInCrashLog(log);
    REQUIRE(record.has_value());
    REQUIRE_FALSE(record->calls.empty());
    CHECK(record->calls.size() >= 2u);
}

} // namespace

// Plays the game as a child process until it faults as a kind names.
int wickstandFaultChild(const char* kind, const char* folder) {
#ifdef _WIN32
    // As a player's game is started, so that Windows would show its dialog
    // if the game's filter didn't end it first.
    SetErrorMode(0);
#endif
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "offscreen",
                            SDL_HINT_OVERRIDE);
    SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, "dummy",
                            SDL_HINT_OVERRIDE);
    SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software",
                            SDL_HINT_OVERRIDE);
    SDL_SetMainReady();
    wickstandCatchesFaults = true;
    std::string program = "Wickstand";
    std::string option = "--save-folder";
    std::string name = folder;
    char* args[] = {program.data(), option.data(), name.data(), nullptr};
    void* state = nullptr;
    if (SDL_AppInit(&state, 3, args) != SDL_APP_CONTINUE) {
        return 2;
    }
    SDL_Event key = keyDown(SDL_SCANCODE_SPACE);
    SDL_AppEvent(state, &key);
    for (int frame = 0; frame < 30; ++frame) {
        SDL_AppIterate(state);
        SDL_Delay(5);
    }
    const std::string asked = kind;
    wickstandTrial = asked == "elsewhere" ? &faultElsewhere
                     : asked == "terminate" ? &terminateNow
                                            : &writeNowhere;
    SDL_AppIterate(state);
    return 3;
}

TEST_CASE("A fault on the game's thread ends the game at once and leaves "
          "its crash log whole" *
          doctest::skip(!kFaultsReachTheGame)) {
    SaveFolder folder("fault-here");
    const Ended ended = faultInChild("here", folder.name(), folder);
    checkFaulted(ended, std::string(kFaultError) + ", code 0xc0000005, 0x");
    REQUIRE(ended.log.has_value());
    CHECK(ended.log->find(" into the game's program\n") != std::string::npos);
}

TEST_CASE("A fault on another thread ends the game at once and leaves its "
          "crash log whole" *
          doctest::skip(!kFaultsReachTheGame)) {
    SaveFolder folder("fault-elsewhere");
    const Ended ended = faultInChild("elsewhere", folder.name(), folder);
    checkFaulted(ended, std::string(kFaultError) + ", code 0xc0000005, 0x");
}

TEST_CASE("std::terminate ends the game at once and leaves its crash log "
          "whole" *
          doctest::skip(!kFaultsReachTheGame)) {
    SaveFolder folder("fault-terminate");
    const Ended ended = faultInChild("terminate", folder.name(), folder);
    checkFaulted(ended, kTerminateError);
}

TEST_CASE("A fault where no crash log can be written still ends the game "
          "at once" *
          doctest::skip(!kFaultsReachTheGame)) {
    SaveFolder folder("fault-unwritable");
    // The saves folder is beneath a file, so nothing can be written there.
    folder.write("a file", "not a folder\n");
    const Ended ended =
        faultInChild("here", folder.name() + "/a file/saves", folder);
    CHECK(ended.inTime);
    CHECK(ended.code != 0);
    CHECK_FALSE(ended.log.has_value());
}
