// SDL's main callbacks. SDL calls them in place of a loop of the program's
// own, which is what lets the same program run in a browser. They open the
// window and run the program's app in it, and from Chapter 23, tell it the
// window's size in pixels, and in a browser, never end the program. From
// Chapter 30, they watch for crashes from the start, wait for the last
// save as the program closes, and answer the release check's two asks, as
// docs/SHIP.md says, and from Chapter 30's seams, on Windows, make the
// program's folder the working folder as it starts. From Part 6's review,
// the release check asks more of them, and an ordinary quit lets the app
// settle its saves while the window's still open

// This makes SDL_main.h set SDL up to call the four functions below
#define SDL_MAIN_USE_CALLBACKS 1

#include <cstddef>   // std::size_t, for a sound's size
#include <cstring>   // std::strcmp, to read them
#include <filesystem>  // std::filesystem, for the working folder
#include <memory>    // std::unique_ptr and std::make_unique, for the app
#include <stdexcept>  // std::runtime_error, the error the game didn't raise
#include <string>    // std::string, for what the load check missed
#include <vector>    // std::vector, for what the pointer makes of an event
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "App.h"
#include "Assets.h"
#include "Browser.h"
#include "Crash.h"
#include "GameError.h"
#include "Pointer.h"
#include "ProgramFolder.h"
#include "Saves.h"
#include "Window.h"
#ifdef __EMSCRIPTEN__
#include "BrowserPage.h"
#endif

namespace
{

// From Chapter 30: how long, in milliseconds, the title check waits while
// something other than the title shows before it says the title never
// came, as docs/SHIP.md says
constexpr Uint64 TITLE_CHECK_WAIT = 10000;

// From Part 6's review: what the crash check asks for at the title's first
// frame, by WICKDOWN_CRASH_CHECK's value, as docs/SHIP.md says: 1, the
// crash check's error, which the game raises itself; fault, a real fault,
// a write to memory that isn't there; other, an error the game didn't
// raise, whose words name a private path, which the log mustn't carry; or
// practice, the crash check's error once the practice fight the check
// knows has begun and its first turn has ended
enum class CrashCheck
{
    None,
    Error,
    Fault,
    Other,
    Practice,
};

// From Chapter 30: what the release check asks of the game, by its
// environment, as docs/SHIP.md says, read once as the program starts: to
// close at the title's first frame, with WICKDOWN_TITLE_CHECK, or to crash
// there, with WICKDOWN_CRASH_CHECK, as CrashCheck says; and from Part 6's
// review, to load everything the game loads after its title, there, with
// WICKDOWN_LOAD_CHECK. None changes anything else, and a browser has none
struct Checks
{
    bool title = false;
    CrashCheck crash = CrashCheck::None;
    bool load = false;       // from Part 6's review
    Uint64 otherSince = 0;   // when something other than the title began
                             // to show, or 0 if nothing has yet
};

// This variable of the environment, where the game can be started with
// one, which a page in a browser can't, or "" if it isn't set
const char* setTo(const char* name)
{
    const char* value = platform::inBrowser() ? nullptr : SDL_getenv(name);
    return value == nullptr ? "" : value;
}

// Whether this variable of the environment is set to 1
bool asked(const char* name)
{
    return std::strcmp(setTo(name), "1") == 0;
}

// From Part 6's review: what WICKDOWN_CRASH_CHECK asks for, as CrashCheck
// says, or nothing for any other value
CrashCheck crashAsked()
{
    const char* value = setTo("WICKDOWN_CRASH_CHECK");
    if (std::strcmp(value, "1") == 0)
    {
        return CrashCheck::Error;
    }
    if (std::strcmp(value, "fault") == 0)
    {
        return CrashCheck::Fault;
    }
    if (std::strcmp(value, "other") == 0)
    {
        return CrashCheck::Other;
    }
    if (std::strcmp(value, "practice") == 0)
    {
        return CrashCheck::Practice;
    }
    return CrashCheck::None;
}

// From Part 6's review: writes to memory that isn't there, a real fault,
// for the crash check
void fault()
{
    volatile int* nowhere = nullptr;
    *nowhere = 1;
}

// From Part 6's review: crashes as the crash check asks, at the title's
// first frame, never returning
[[noreturn]] void crash(platform::App& app, CrashCheck asked)
{
    if (asked == CrashCheck::Fault)
    {
        fault();
    }
    if (asked == CrashCheck::Other)
    {
        throw std::runtime_error(
            "Couldn't open \"D:\\Private Files\\Family\\notes.txt\" on "
            "\\\\home-pc\\share, path=D:\\Private\\notes.txt, for Pat");
    }
    if (asked == CrashCheck::Practice && !app.startCheckFight())
    {
        SDL_Log("The crash check couldn't start its practice fight");
    }
    throw platform::GameError(platform::Raised::CrashCheck);
}

// From Part 6's review: the file at this path as a player names it, from
// the program's folder, with Windows' separator, as
// assets\pictures\cards\brace.png
std::string namedFromProgram(const std::string& path)
{
    std::string name =
        platform::withoutFolder(path, platform::programFolder());
    for (char& c : name)
    {
        c = c == '/' ? '\\' : c;
    }
    return name;
}

// From Part 6's review: loads everything the game loads after its title,
// as the load check asks, as the app's filesToLoad() names it: each
// picture through the assets, as the canvas reads one, and each sound
// whole, as the sound reads one; says what it loaded and each file it
// couldn't in SDL's log, and closes the game with 0 if all loaded, or 1
SDL_AppResult checkLoads(const platform::App& app)
{
    const platform::App::CheckFiles files = app.filesToLoad();
    std::vector<std::string> missing;
    int pictures = 0;
    for (const std::string& name : files.pictures)
    {
        SDL_Surface* surface = platform::loadPicture(name);
        if (surface == nullptr)
        {
            missing.push_back(namedFromProgram(name + ".png"));
            continue;
        }
        SDL_DestroySurface(surface);
        ++pictures;
    }
    int sounds = 0;
    for (const std::string& path : files.sounds)
    {
        std::size_t size = 0;
        void* bytes = SDL_LoadFile(path.c_str(), &size);
        SDL_free(bytes);
        if (bytes == nullptr || size == 0)
        {
            missing.push_back(namedFromProgram(path));
            continue;
        }
        ++sounds;
    }
    SDL_Log("The load check loaded %d pictures and %d sounds", pictures,
            sounds);
    for (const std::string& file : missing)
    {
        SDL_Log("The load check couldn't load %s", file.c_str());
    }
    return missing.empty() && pictures > 0 && sounds > 0 ? SDL_APP_SUCCESS
                                                         : SDL_APP_FAILURE;
}

// What the callbacks keep between calls. The app is destroyed before the
// window, so it can still use the renderer as it goes. From Part 4's
// review, a finger's release is held back until SDL says whether the
// finger lifted or its touch was called off, as Pointer.h says
struct Program
{
    platform::Window window;
    std::unique_ptr<platform::App> app;
    platform::TouchRelease touch;
    Checks checks;   // from Chapter 30
};

// From Chapter 30: what the release check asks of the frame just shown,
// as docs/SHIP.md says: at the title's first frame, lit or in the Dark, as
// App::shows() says, the crash check crashes, as crash() does, from Part
// 6's review the load check loads everything, as checkLoads() does, and
// the title check closes the game, with 0; while anything else shows, for
// as long as TITLE_CHECK_WAIT, the title check closes it with 1. With
// none asked, the game goes on
SDL_AppResult checkFrame(Program& program)
{
    Checks& checks = program.checks;
    if (!checks.title && checks.crash == CrashCheck::None && !checks.load)
    {
        return SDL_APP_CONTINUE;
    }
    const bool title = program.app->shows() != platform::Shows::Other;
    if (title && checks.crash != CrashCheck::None)
    {
        crash(*program.app, checks.crash);
    }
    if (title && checks.load)
    {
        return checkLoads(*program.app);
    }
    if (!checks.title)
    {
        return SDL_APP_CONTINUE;
    }
    if (title)
    {
        SDL_Log("The title check saw the title");
        return SDL_APP_SUCCESS;
    }
    const Uint64 now = SDL_GetTicks();
    if (checks.otherSince == 0)
    {
        checks.otherSince = now == 0 ? 1 : now;
    }
    else if (now - checks.otherSince >= TITLE_CHECK_WAIT)
    {
        SDL_Log("The title check saw no title in %llu seconds",
                static_cast<unsigned long long>(TITLE_CHECK_WAIT / 1000));
        return SDL_APP_FAILURE;
    }
    return SDL_APP_CONTINUE;
}

// From Chapter 30's seams: on Windows, makes the program's folder, as
// SDL_GetBasePath() gives it, the working folder, so a build that names
// the folders of its files from there, as the release does, finds them
// wherever its folder is copied and however it's started, as docs/SHIP.md
// says. A build that names its folders in full, as Debug does, reads them
// as before. A browser has no program's folder, so there it changes
// nothing, and a folder it can't change to it says in SDL's log
void workInProgramFolder()
{
    if (platform::inBrowser())
    {
        return;
    }
    const char* folder = SDL_GetBasePath();
    if (folder == nullptr)
    {
        SDL_Log("Couldn't find the program's folder: %s", SDL_GetError());
        return;
    }

    // SDL names it in UTF-8, as std::filesystem reads a u8string
    const std::u8string named(reinterpret_cast<const char8_t*>(folder));
    std::error_code problem;
    std::filesystem::current_path(std::filesystem::path(named), problem);
    if (problem)
    {
        SDL_Log("Couldn't work in the program's folder, %s: %s", folder,
                problem.message().c_str());
    }
}

// The program that SDL hands back to each callback
Program& programIn(void* appstate)
{
    return *static_cast<Program*>(appstate);
}

// From Chapter 23: tells the app the window's size in pixels now
void tellSize(Program& program)
{
    int width = 0;
    int height = 0;
    program.window.pixelSize(width, height);
    program.app->resize(width, height);
}

// From Part 4's review: does what the pointer says to with an event, in
// order: hands the app each event, or calls its press off. Returns whether
// the program goes on, as the app's handle() says
bool follow(Program& program, const std::vector<platform::PointerStep>& steps)
{
    bool goesOn = true;
    for (const platform::PointerStep& step : steps)
    {
        if (step.cancels)
        {
            program.app->cancelPress();
        }
        else if (!program.app->handle(step.event))
        {
            goesOn = false;
        }
    }
    return goesOn;
}

}

// Starts SDL, makes the program's app and opens its window
SDL_AppResult SDL_AppInit(void** appstate, int, char*[])
{
    // From Chapter 30, an error nothing expects leaves a crash log from the
    // very start, as Crash.h says, and from Chapter 30's seams, the
    // program works in its own folder, wherever it was started from
    platform::watchForCrashes();
    workInProgramFolder();

    // From Chapter 23, a mouse and a finger are one pointer, as Pointer.h
    // says: SDL makes the first finger down the mouse, and ignores others
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("Couldn't start SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    auto program = std::make_unique<Program>();
    program->checks.title = asked("WICKDOWN_TITLE_CHECK");
    program->checks.crash = crashAsked();
    program->checks.load = asked("WICKDOWN_LOAD_CHECK");
    program->app = platform::makeApp();
    if (program->app == nullptr ||
        !program->window.open(program->app->title()))
    {
        return SDL_APP_FAILURE;
    }
    tellSize(*program);

    *appstate = program.release();
    return SDL_APP_CONTINUE;
}

// Hands one event to the app, with its positions in game units, and from
// Chapter 23, tells it each new size of the window first. A page in a
// browser can't quit, so there the app's asking to close changes nothing,
// and from Chapter 24, nor does SDL's saying the window is closing
SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event)
{
    // SDL_EVENT_QUIT is what the window's close button sends
    if (event->type == SDL_EVENT_QUIT)
    {
        return platform::inBrowser() ? SDL_APP_CONTINUE : SDL_APP_SUCCESS;
    }

    Program& program = programIn(appstate);
    if (event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
    {
        tellSize(program);
    }
    program.window.toGameUnits(*event);
    const bool goesOn =
        follow(program, program.touch.take(*event)) || platform::inBrowser();
    return goesOn ? SDL_APP_CONTINUE : SDL_APP_SUCCESS;
}

// Draws one frame: clears the window, lets the app draw, and shows it, and
// from Chapter 24, in the browser's build, tells the page it was shown, and
// from Part 4's review, what it showed
SDL_AppResult SDL_AppIterate(void* appstate)
{
    Program& program = programIn(appstate);

    // From Part 4's review, a finger's release that SDL never said the
    // finger's lifting or calling off of, by now, is handed on as it came
    if (!follow(program, program.touch.beforeFrame()) &&
        !platform::inBrowser())
    {
        return SDL_APP_SUCCESS;
    }
    program.window.clear();
    program.app->draw(program.window.renderer());
    program.window.show();
#ifdef __EMSCRIPTEN__
    // From Part 4's review, with what the frame showed, so the page fetches
    // what comes later only once the title shows, and starts its audio
    // only at the title's first click or key
    platform::page::frameShown(program.app->shows());
#endif
    return checkFrame(program);
}

// Destroys the app and closes the window, and from Chapter 30, waits for
// every save asked for to be written or to fail, as Saves.h says. From
// Part 6's review, on an ordinary quit, on Windows, the app settles its
// saves first, with the window still open, as App::closing() says; a
// browser writes its saves at once, and never quits. SDL calls SDL_Quit()
// itself once this returns
void SDL_AppQuit(void* appstate, SDL_AppResult result)
{
    Program* program = static_cast<Program*>(appstate);
    if (program != nullptr && program->app != nullptr &&
        result == SDL_APP_SUCCESS && !platform::inBrowser())
    {
        program->app->closing();
    }
    delete program;
    platform::finishSaves();
}
