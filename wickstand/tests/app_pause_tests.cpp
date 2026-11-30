// Tests of the program pausing its run by itself, when its window loses
// focus, is hidden or is minimized, as a browser's page is when its tab is
// out of sight, and running no steps for the time it's away, even when
// it's shown again and goes on before the next frame comes. The program
// plays as a browser allows, so that the dev screen hands each record it
// saves over as a download, into the test's own folder, and the steps the
// run has taken are read from the records' names, on every build.
#include <doctest/doctest.h>

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

#include "app_program.h"
#include "app_save_folder.h"

namespace {

// Runs the program's frames until a number of milliseconds of real time
// have passed, which would run that time's steps, a quarter of a second's
// at most in a frame, were the run going on.
void framesFor(void* state, Uint64 milliseconds) {
    const Uint64 until = SDL_GetTicks() + milliseconds;
    while (SDL_GetTicks() < until) {
        REQUIRE(SDL_AppIterate(state) == SDL_APP_CONTINUE);
    }
}

// Waits a number of milliseconds of real time without a frame, as a
// browser sends none to a hidden page.
void noFramesFor(Uint64 milliseconds) {
    const Uint64 until = SDL_GetTicks() + milliseconds;
    while (SDL_GetTicks() < until) {
    }
}

// Hands the program events, all before one frame, as SDL does with those
// that came while no frames did.
void handOver(void* state, std::initializer_list<SDL_Event> events) {
    for (SDL_Event event : events) {
        CHECK(SDL_AppEvent(state, &event) == SDL_APP_CONTINUE);
    }
}

// Returns an event of a kind that has no more to it, such as the window
// being hidden.
SDL_Event eventOf(SDL_EventType kind) {
    SDL_Event event{};
    event.type = kind;
    return event;
}

// Returns the most steps that any record in a test's folder holds, by its
// name, such as seed-7-step-18001-call-240.txt, which is how many the run
// had taken when the last was saved, since a run's steps never fall.
int64_t stepsSaved(const SaveFolder& folder) {
    int64_t most = -1;
    for (const std::string& name : recordsIn(folder)) {
        const size_t at = name.find("-step-") + 6;
        most = std::max<int64_t>(most, std::stoll(name.substr(at)));
    }
    return most;
}

// Brings up the dev screen, which holds the run, and has it hand over the
// record so far, with its last line picked if it isn't yet, and returns
// how many steps the run had taken, with the dev screen left up.
int64_t saveRecord(void* state, const SaveFolder& folder, bool first) {
    pressAndRun(state, SDL_SCANCODE_F1);
    if (first) {
        pressAndRun(state, SDL_SCANCODE_UP);
    }
    pressAndRun(state, SDL_SCANCODE_RETURN);
    return stepsSaved(folder);
}

} // namespace

TEST_CASE("The program pauses its run when its window loses focus, is "
          "hidden or is minimized, and runs no steps until it goes on") {
    for (SDL_EventType kind :
         {SDL_EVENT_WINDOW_FOCUS_LOST, SDL_EVENT_WINDOW_HIDDEN,
          SDL_EVENT_WINDOW_MINIMIZED}) {
        CAPTURE(static_cast<int>(kind));
        SaveFolder folder("paused");
        void* state = nullptr;
        SDL_AppResult started = startUnseen(&state, folder, true);
        REQUIRE(started == SDL_APP_CONTINUE);
        lightTheLamp(state, true);
        framesFor(state, 100);
        const int64_t before = saveRecord(state, folder, true);
        CHECK(before > 0);
        // The dev screen goes down, and the window out of sight, before
        // the next frame, and a third of a second of frames follows.
        handOver(state, {keyDown(SDL_SCANCODE_ESCAPE), eventOf(kind)});
        framesFor(state, 300);
        CHECK(saveRecord(state, folder, false) == before);
        // Under the dev screen, the pause screen is up, and P goes on.
        pressAndRun(state, SDL_SCANCODE_ESCAPE);
        pressAndRun(state, SDL_SCANCODE_P);
        framesFor(state, 300);
        CHECK(saveRecord(state, folder, false) > before);
        SDL_AppQuit(state, started);
        SDL_Quit();
    }
}

TEST_CASE("A page hidden, shown and gone on with before its next frame runs "
          "no steps for the time it was away") {
    SaveFolder folder("shown");
    void* state = nullptr;
    SDL_AppResult started = startUnseen(&state, folder, true);
    REQUIRE(started == SDL_APP_CONTINUE);
    lightTheLamp(state, true);
    framesFor(state, 100);
    const int64_t before = saveRecord(state, folder, true);
    // The dev screen goes down, and then, with no frame for a third of a
    // second, the page is hidden, shown and gone on with by P, all handed
    // over before the frame that follows.
    handOver(state, {keyDown(SDL_SCANCODE_ESCAPE)});
    noFramesFor(300);
    handOver(state, {eventOf(SDL_EVENT_WINDOW_HIDDEN),
                     eventOf(SDL_EVENT_WINDOW_SHOWN),
                     keyDown(SDL_SCANCODE_P)});
    CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
    CHECK(saveRecord(state, folder, false) == before);
    SDL_AppQuit(state, started);
    SDL_Quit();
}
