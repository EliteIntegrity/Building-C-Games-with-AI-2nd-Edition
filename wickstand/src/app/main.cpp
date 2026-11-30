// The program: SDL's four callbacks, which say what the device allows,
// open the window and the speakers, load the save, turn keys and the mouse
// into the flow's commands and pointer, run the steps that are due, draw
// each frame, hand it to the sound, and write the save whenever it changes.
// An error they didn't expect leaves a crash log in the saves folder,
// which the next start tells of on the title. In a browser, they tell the
// page whether the game started.

// SDL runs the main loop and calls the four SDL_App functions below. The
// tests build this file again with SDL_MAIN_HANDLED, which leaves out
// SDL's own main, so that they can call the four themselves.
#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <exception>
#include <memory>
#include <string>

#include "app/crash.h"
#include "app/devices.h"
#include "app/files.h"
#include "app/input.h"
#include "app/speakers.h"
#include "base/vec2.h"
#include "flow/crash.h"
#include "flow/flow.h"
#include "flow/layout.h"
#include "look/look.h"
#include "look/words.h"
#include "rules/record.h"
#include "sound/sound.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/em_js.h>

// The two functions below are written in JavaScript, for the browser, and
// tell the game's page, src/app/page.html, whether the game started, so
// that it hides its note only once it has, and otherwise says why not.
// Each is declared with C's linkage at the file's own scope, where
// Emscripten's linker finds it, so each name begins with the game's. Where
// there's no such page, as in Node, which runs the tests, they do nothing.
EM_JS_DEPS(wickstand_start, "$UTF8ToString");

// Tells the page that the game has started.
EM_JS(void, wickstandStarted, (), {
    if (typeof Module.wickstandStarted === 'function') {
        Module.wickstandStarted();
    }
});

// Tells the page that the game couldn't start, and why.
EM_JS(void, wickstandCouldntStart, (const char* why), {
    if (typeof Module.wickstandCouldntStart === 'function') {
        Module.wickstandCouldntStart(UTF8ToString(why));
    }
});
#endif

#ifdef SDL_MAIN_HANDLED
// For the tests only, which build this file again without SDL's own main:
// a frame and a press first call this, if it's set, so that a test can
// make an error the game didn't expect, or a fault.
void (*wickstandTrial)() = nullptr;

// For the tests only: whether the program catches faults, as the game
// always does, which only a test's child process, which faults, asks for.
bool wickstandCatchesFaults = false;
#endif

namespace {

#ifdef __EMSCRIPTEN__
// The window is resizable, and its page, src/app/page.html, sizes its
// canvas to fill the browser's window, which SDL follows as it's resized.
// SDL's own way to fill the page, SDL_WINDOW_FILL_DOCUMENT, isn't used,
// since SDL 3.4.2 hides the page's other elements by moving them, and can
// fail to put the canvas back, and leaves the canvas the wrong size when
// the page's zoom returns to 100%. The window is drawn in the screen's own
// pixels, as on Windows, rather than the page's, which a screen set to
// show things larger, or a zoomed page, would stretch and blur.
constexpr SDL_WindowFlags kWindowFlags =
    SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
#else
// The window is resizable, to any size.
constexpr SDL_WindowFlags kWindowFlags = SDL_WINDOW_RESIZABLE;
#endif

// Everything the program keeps between SDL's calls.
struct App {
    // Starts the flow, with a run made from a seed, on a device that
    // allows what the app says it does.
    App(uint64_t seed, const Device& device) : flow(seed, device) {}

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    std::unique_ptr<Look> look;
    Sound sound;
    std::unique_ptr<Speakers> speakers;  // opened once the sound may start,
                                         // and closed before the sound goes
    Flow flow;
    Uint64 lastTicks = 0;  // when the last frame began, in nanoseconds
    std::string saveFolder;     // the folder the save is kept in
    std::string downloads;      // the folder that stands for the player's
                                // downloads, outside a browser
    bool saveWritable = false;  // whether the save's file may be written
    Save saveSeen;              // the save as this session last read or
                                // wrote it, which another may change
    bool soundOn = true;        // whether the sound was last turned on
    bool titleLogged = false;   // whether the log says the title is up
};

// What the program was doing when it was last asked, such as "a frame".
const char* doing = "the start";

// Leaves a crash log in the saves folder for an error the game didn't
// expect, which the next start tells of, written out from the text the
// flow kept ready, with the run's record to its last finished call and,
// for what went wrong, only "an unexpected error", never the error's own
// words. They go in SDL's log alone, which stays on this computer. Says
// so in the log, and returns that the game must stop, whatever happens.
SDL_AppResult crashed(const char* what) noexcept {
    const bool left = leaveCrashLog(kUnexpectedError);
    SDL_Log("%s %s stopped on an error it didn't expect, during %s, which "
            "said: %s. %s",
            kGameName, kGameVersion, doing, what,
            left ? "Its crash log is crash.txt, in the saves folder"
                 : "It left no crash log");
    return SDL_APP_FAILURE;
}

// Does one of SDL's callbacks' work, noting what the game is doing, and
// if an error the game didn't expect comes out of it, leaves a crash log
// and returns that the game must stop.
template <typename Work>
SDL_AppResult guarded(const char* what, Work&& work) {
    doing = what;
    crashDuring(what);
    try {
        return work();
    } catch (const std::exception& error) {
        return crashed(error.what());
    } catch (...) {
        return crashed("nothing of itself");
    }
}

// Returns the folder named after an option on the command line, such as
// --save-folder, as the tests name a folder of their own, or else the one
// it falls back on.
std::string folderFrom(int argc, char* argv[], const char* option,
                       const std::string& otherwise) {
    for (int i = 1; i + 1 < argc; ++i) {
        if (SDL_strcmp(argv[i], option) == 0) {
            return argv[i + 1];
        }
    }
    return otherwise;
}

// Returns what the device allows: the one the game is built for, or a
// browser, given --as-browser on the command line, so that the tests can
// try what a browser allows on Windows. The save is kept as the build
// keeps it either way.
Device deviceFrom(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        if (SDL_strcmp(argv[i], "--as-browser") == 0) {
            return kBrowser;
        }
    }
    return kThisDevice;
}

// Opens the speakers once the sound may start: at once where the device
// allows it, and in a browser at the first key or button pressed, before
// which nothing may be heard. Without speakers, the game plays on in
// silence.
void startSpeakers(App& app) {
    if (!app.speakers && app.flow.soundMayStart()) {
        app.speakers = std::make_unique<Speakers>(app.sound);
    }
}

// Turns the sound off or on as the save says, if it has changed, through
// the speakers' lock once they're open.
void soundAsSaved(App& app) {
    const bool on = !app.flow.save().soundOff;
    if (on != app.soundOn) {
        app.soundOn = on;
        if (app.speakers) {
            app.speakers->setOn(on);
        } else {
            app.sound.setOn(on);
        }
    }
}

// Writes the save if it has changed since it was last written, where it
// may be written, as this session's changes on the latest save, which
// another session, such as another tab, may have written meanwhile. The
// flow then has that save's best time and runs won, and keeps the sound
// as it's set here. Writing stops if the latest can't be read.
void keepSave(App& app) {
    if (!app.flow.saveChanged()) {
        return;
    }
    if (app.saveWritable) {
        const Save now = app.flow.save();
        const KeptSave kept = storeSave(app.saveFolder, app.saveSeen, now);
        app.saveWritable = !kept.stopped;
        if (kept.written) {
            Save seen = kept.save;
            seen.soundOff = now.soundOff;
            app.flow.useSave(seen);
            app.saveSeen = seen;
        }
    }
    app.flow.saveWritten();
}

// Returns a seed for a new run, from the clocks, so that each run differs.
uint64_t freshSeed() {
    SDL_Time now = 0;
    SDL_GetCurrentTime(&now);
    return static_cast<uint64_t>(now) ^ SDL_GetPerformanceCounter();
}

// Says whether there's a screen to wait for, which there isn't under SDL's
// offscreen video driver, as in the tests.
bool hasScreen() {
    const char* driver = SDL_GetCurrentVideoDriver();
    return driver && SDL_strcmp(driver, "offscreen") != 0;
}

// Switches the window between filling the screen and being a window.
void toggleFullscreen(SDL_Window* window) {
    bool full = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
    SDL_SetWindowFullscreen(window, !full);
}

// Says why the game couldn't start, in its log and, in a browser, on its
// page, and returns that it couldn't.
SDL_AppResult couldntStart(const std::string& why) {
    SDL_Log("%s", why.c_str());
#ifdef __EMSCRIPTEN__
    wickstandCouldntStart(why.c_str());
#endif
    return SDL_APP_FAILURE;
}

// Returns where a mouse event's pointer is in the view, in the view's own
// pixels, however the view is fitted to the window.
Vec2 pointerInView(SDL_Renderer* renderer, const SDL_Event& event) {
    // SDL gives the pointer in the window's own measure, which can differ
    // from its pixels on a screen set to show things larger.
    SDL_Event inPixels = event;
    SDL_ConvertEventToRenderCoordinates(renderer, &inPixels);
    Vec2 at = inPixels.type == SDL_EVENT_MOUSE_MOTION
                  ? Vec2{inPixels.motion.x, inPixels.motion.y}
                  : Vec2{inPixels.button.x, inPixels.button.y};
    int width = 0;
    int height = 0;
    SDL_GetCurrentRenderOutputSize(renderer, &width, &height);
    return toView(fitView(width, height), at);
}

// Tells the title of the crash log the last session left, if it left one,
// under the name it has now, so that only this start tells of it.
void tellOfCrash(App& app) {
    const std::string told = crashToTell(app.saveFolder);
    if (!told.empty()) {
        app.flow.tellCrash(folderShown(app.saveFolder, appDataFolder()) +
                           told);
        // The log names it in full, as the title may not have room to.
        const std::string& folder = app.saveFolder;
        const bool ends = folder.ends_with('/') || folder.ends_with('\\');
        const std::string full = folder + (ends ? "" : "/") + told;
        SDL_Log("The last session stopped on an error. Its crash log is %s",
                full.c_str());
    }
}

// Starts SDL, loads the save, and opens the window and the speakers, once,
// when the program starts. Whatever the save holds, the game starts. In a
// browser, it tells the page whether it did.
SDL_AppResult startApp(void** state, int argc, char* argv[]) {
    SDL_SetAppMetadata(kGameName, kGameVersion, "com.wickstand.game");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return couldntStart(std::string("Couldn't start SDL: ") +
                            SDL_GetError());
    }
    // Until the saves folder is known, an error leaves no crash log.
    crashLogFor("");
    auto* app = new App(freshSeed(), deviceFrom(argc, argv));
    *state = app;
    // The save is kept in SDL's folder for the user's files. A record
    // handed over as a download outside a browser, as given --as-browser,
    // goes in SDL's folder for the user's downloads. The command line may
    // name others, as the tests do.
    app->saveFolder = folderFrom(argc, argv, "--save-folder", userFolder());
    // The crash log is kept ready from now on, after every finished call
    // on the run, and a fault writes it out.
    app->flow.keepLogReady(&crashLogFor(app->saveFolder));
#ifdef SDL_MAIN_HANDLED
    if (wickstandCatchesFaults) {
        catchFaults();
    }
#else
    catchFaults();
#endif
    if (app->flow.device().recordsDownload) {
        app->downloads = folderFrom(argc, argv, "--downloads-folder",
                                    downloadsFolder());
    }
    const StartingSave start = loadSave(app->saveFolder);
    app->saveWritable = start.writable;
    app->saveSeen = start.save;
    app->flow.useSave(start.save);
    tellOfCrash(*app);
    // The window starts at twice the view's size, and can be resized to
    // any size, as a browser's page can, with the view fitted to it.
    if (!SDL_CreateWindowAndRenderer(kGameName, kViewWidth * 2,
                                     kViewHeight * 2, kWindowFlags,
                                     &app->window, &app->renderer)) {
        return couldntStart(std::string("Couldn't open the window: ") +
                            SDL_GetError());
    }
    // Draw once per screen refresh, rather than as fast as the PC can.
    if (hasScreen()) {
        SDL_SetRenderVSync(app->renderer, 1);
    }
    app->look = std::make_unique<Look>(app->renderer);
    if (!app->look->ready()) {
        return couldntStart(std::string("Couldn't draw the cave: ") +
                            SDL_GetError());
    }
    startSpeakers(*app);
    soundAsSaved(*app);
    app->lastTicks = SDL_GetTicksNS();
#ifdef __EMSCRIPTEN__
    wickstandStarted();
#endif
    return SDL_APP_CONTINUE;
}

// Passes each key to the flow as a command, and the mouse as its pointer,
// handles the keys that fill the screen itself, and opens the speakers
// once a press lets the sound start, which in a browser only one it
// counts as the player's own can, and Escape can't (see app/speakers.h).
SDL_AppResult onEvent(App* app, SDL_Event* event) {
#ifdef SDL_MAIN_HANDLED
    if (wickstandTrial) {
        wickstandTrial();
    }
#endif
    switch (event->type) {
    case SDL_EVENT_QUIT:
        // Closing the only window makes SDL send a quit event.
        return SDL_APP_SUCCESS;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
    case SDL_EVENT_WINDOW_HIDDEN:
    case SDL_EVENT_WINDOW_MINIMIZED:
        // The run pauses itself when the window loses focus or goes out of
        // sight, as a browser's page does when its tab is hidden, and it
        // then sends no frames until it's shown again.
        app->flow.pauseIfPlaying();
        break;
    case SDL_EVENT_MOUSE_MOTION:
        app->flow.point(pointerInView(app->renderer, *event), false);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event->button.button == SDL_BUTTON_LEFT) {
            app->flow.point(pointerInView(app->renderer, *event), true,
                            soundUnlocked());
        }
        break;
    case SDL_EVENT_KEY_DOWN: {
        SDL_Scancode code = event->key.scancode;
        if (event->key.repeat || isModifier(code)) {
            break;
        }
        // Where the sound waits for a first press, even F11's only starts
        // it, as the flow has every first press do.
        bool alt = (event->key.mod & SDL_KMOD_ALT) != 0;
        bool fill = code == SDL_SCANCODE_F11 ||
                    (alt && code == SDL_SCANCODE_RETURN);
        if (fill && !app->flow.soundWaits()) {
            toggleFullscreen(app->window);
        } else {
            app->flow.press(commandFor(code), soundUnlocked());
        }
        break;
    }
    default:
        break;
    }
    startSpeakers(*app);
    return app->flow.quitting() ? SDL_APP_SUCCESS : SDL_APP_CONTINUE;
}

// Saves the record the dev screen asked for, beside the game or as a
// download, as the device has it, runs the steps that are due
// since the last frame, draws this one, hands it to the sound, and writes
// the save if it changed. The log says when the title is first up.
SDL_AppResult onFrame(App* app) {
#ifdef SDL_MAIN_HANDLED
    if (wickstandTrial) {
        wickstandTrial();
    }
#endif
    Uint64 now = SDL_GetTicksNS();
    auto elapsed = static_cast<int64_t>(now - app->lastTicks);
    app->lastTicks = now;

    // A record is saved before the run moves on, so that it holds the run
    // as the dev screen showed it, even if the screen went down since.
    Flow& flow = app->flow;
    if (flow.saveWanted()) {
        const std::string text = writeRecord(flow.run().record());
        flow.recordSaved(
            flow.device().recordsDownload
                ? handOver(app->downloads, flow.recordName(), text)
                : saveBesideGame(kRecordsFolder, flow.recordName(), text));
    }
    flow.advance(elapsed, steeringFromKeys(SDL_GetKeyboardState(nullptr)));
    soundAsSaved(*app);
    app->look->draw(flow);
    // The log says the title is up only once a frame of it was shown.
    const bool shown = SDL_RenderPresent(app->renderer);
    if (shown && !app->titleLogged && flow.run().phase() == Phase::Title) {
        SDL_Log("%s %s drew its title", kGameName, kGameVersion);
        app->titleLogged = true;
    }
    // The sound hears the same frame, gathered before the speakers' lock is
    // taken, so that it's held only while the sound is handed it. Until
    // the speakers are open, it hears nothing, so nothing waits to burst
    // out once they are.
    if (app->speakers) {
        app->speakers->hear(hearingOf(flow));
    }
    keepSave(*app);

#ifndef __EMSCRIPTEN__
    // Rest while the window is out of sight, instead of spinning.
    if (SDL_GetWindowFlags(app->window) & SDL_WINDOW_MINIMIZED) {
        SDL_Delay(30);
    }
#endif
    return flow.quitting() ? SDL_APP_SUCCESS : SDL_APP_CONTINUE;
}

} // namespace

// Starts the program, beginning its log with the game's name and version.
SDL_AppResult SDL_AppInit(void** state, int argc, char* argv[]) {
    SDL_Log("%s %s starts", kGameName, kGameVersion);
    return guarded("the start",
                   [&] { return startApp(state, argc, argv); });
}

// Passes each event to the program.
SDL_AppResult SDL_AppEvent(void* state, SDL_Event* event) {
    auto* app = static_cast<App*>(state);
    return guarded("a press", [&] { return onEvent(app, event); });
}

// Runs and draws one frame of the program.
SDL_AppResult SDL_AppIterate(void* state) {
    auto* app = static_cast<App*>(state);
    return guarded("a frame", [&] { return onFrame(app); });
}

// Writes the save if a last press changed it, and frees everything at the
// end, before SDL closes the window.
void SDL_AppQuit(void* state, SDL_AppResult) {
    auto* app = static_cast<App*>(state);
    if (!app) {
        return;
    }
    guarded("the end", [&] {
        keepSave(*app);
        return SDL_APP_SUCCESS;
    });
    // The speakers close before the sound that feeds them goes, and the
    // look's textures go before the renderer that made them.
    app->speakers.reset();
    app->look.reset();
    if (app->renderer) {
        SDL_DestroyRenderer(app->renderer);
    }
    if (app->window) {
        SDL_DestroyWindow(app->window);
    }
    delete app;
}
