// Tests of the app: its keys and steering, the files it saves, and the
// program itself, run by calling its four callbacks under SDL's offscreen
// video and dummy audio drivers, so that no window shows and no sound
// plays, with its save in a folder of the test's own, on the device it's
// built for, expecting only what that allows, and as a browser allows.
// The program pausing itself is tried in app_pause_tests.cpp.
#include <doctest/doctest.h>

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include "app/devices.h"
#include "app/files.h"
#include "app/input.h"
#include "app_program.h"
#include "app_save_folder.h"
#include "flow/layout.h"
#include "flow/save.h"
#include "rules/record.h"

namespace {

// Returns the program's one window, or nullptr if it has none.
SDL_Window* onlyWindow() {
    int count = 0;
    SDL_Window** windows = SDL_GetWindows(&count);
    SDL_Window* window = windows && count == 1 ? windows[0] : nullptr;
    SDL_free(windows);
    return window;
}

// Says whether a pixel of what the renderer last drew is black.
bool blackAt(SDL_Surface* drawn, int x, int y) {
    Uint8 r = 0;
    Uint8 g = 0;
    Uint8 b = 0;
    Uint8 a = 0;
    SDL_ReadSurfacePixel(drawn, x, y, &r, &g, &b, &a);
    return r == 0 && g == 0 && b == 0;
}

// Says whether any pixel in a square around a point is lit, not black.
bool litAround(SDL_Surface* drawn, int x, int y) {
    for (int down = -6; down <= 6; ++down) {
        for (int across = -6; across <= 6; ++across) {
            if (!blackAt(drawn, x + across, y + down)) {
                return true;
            }
        }
    }
    return false;
}

// Returns the names of the records saved beside the tests' program, as
// the game's dev screen saves them beside its own, in order.
std::vector<std::string> recordsBeside() {
    std::vector<std::string> names;
    const char* base = SDL_GetBasePath();
    if (!base) {
        return names;
    }
    const std::string folder = std::string(base) + kRecordsFolder;
    int count = 0;
    char** found = SDL_GlobDirectory(folder.c_str(), nullptr, 0, &count);
    for (int i = 0; found && i < count; ++i) {
        names.push_back(found[i]);
    }
    SDL_free(found);
    std::sort(names.begin(), names.end());
    return names;
}

// Says whether steering is the given whole numbers across and down.
bool steers(Steer steer, int32_t x, int32_t y) {
    return steer.x == x && steer.y == y;
}

} // namespace

TEST_CASE("Keys turn into the flow's commands by where they sit") {
    CHECK(commandFor(SDL_SCANCODE_ESCAPE) == Command::Back);
    CHECK(commandFor(SDL_SCANCODE_P) == Command::Pause);
    CHECK(commandFor(SDL_SCANCODE_RETURN) == Command::Confirm);
    // Space takes a card as Enter does, but never leaves a run's end.
    CHECK(commandFor(SDL_SCANCODE_SPACE) == Command::Choose);
    CHECK(commandFor(SDL_SCANCODE_A) == Command::Left);
    CHECK(commandFor(SDL_SCANCODE_RIGHT) == Command::Right);
    CHECK(commandFor(SDL_SCANCODE_1) == Command::Card1);
    CHECK(commandFor(SDL_SCANCODE_KP_2) == Command::Card2);
    CHECK(commandFor(SDL_SCANCODE_3) == Command::Card3);
    CHECK(commandFor(SDL_SCANCODE_R) == Command::Restart);
    CHECK(commandFor(SDL_SCANCODE_M) == Command::Mute);
    CHECK(commandFor(SDL_SCANCODE_UP) == Command::Up);
    CHECK(commandFor(SDL_SCANCODE_W) == Command::Up);
    CHECK(commandFor(SDL_SCANCODE_DOWN) == Command::Down);
    CHECK(commandFor(SDL_SCANCODE_S) == Command::Down);
    CHECK(commandFor(SDL_SCANCODE_F1) == Command::Dev);
    CHECK(commandFor(SDL_SCANCODE_Q) == Command::Other);
    CHECK(isModifier(SDL_SCANCODE_LSHIFT));
    CHECK(isModifier(SDL_SCANCODE_RALT));
    CHECK_FALSE(isModifier(SDL_SCANCODE_W));
}

TEST_CASE("WASD and the arrow keys steer the caver at full tilt") {
    bool keys[SDL_SCANCODE_COUNT] = {};
    CHECK(steers(steeringFromKeys(keys), 0, 0));
    keys[SDL_SCANCODE_W] = true;
    CHECK(steers(steeringFromKeys(keys), 0, -100));
    keys[SDL_SCANCODE_D] = true;
    CHECK(steers(steeringFromKeys(keys), 100, -100));
    // Up and down together cancel out.
    keys[SDL_SCANCODE_DOWN] = true;
    CHECK(steers(steeringFromKeys(keys), 100, 0));
    keys[SDL_SCANCODE_W] = false;
    keys[SDL_SCANCODE_D] = false;
    keys[SDL_SCANCODE_LEFT] = true;
    CHECK(steers(steeringFromKeys(keys), -100, 100));
}

TEST_CASE("A file saved beside the game holds its text, in a folder made "
          "for it") {
    // A folder of the test's own, so that no record the dev screen saved
    // is touched, which is made and then cleared away again.
    const std::string folder = "app-tests-files";
    const std::string text = "wickstand record\nversion 0.0.0\nseed 1\n";
    const std::string saved = saveBesideGame(folder, "saved.txt", text);
    CHECK(saved == folder + "/saved.txt");
    const char* base = SDL_GetBasePath();
    REQUIRE(base != nullptr);
    const std::string where = std::string(base) + folder;
    const std::string path = where + "/saved.txt";
    size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    REQUIRE(data != nullptr);
    CHECK(std::string(static_cast<const char*>(data), size) == text);
    SDL_free(data);
    CHECK(SDL_RemovePath(path.c_str()));
    CHECK(SDL_RemovePath(where.c_str()));
    // A file that can't be made says so with an empty name.
    CHECK(saveBesideGame(folder, "no/such/folder.txt", text).empty());
    SDL_RemovePath(where.c_str());
}

TEST_CASE("The program runs a few hundred frames unseen and unheard, keeps "
          "the sound's switch in its save, and quits on Escape from the "
          "pause screen where its device allows") {
    SaveFolder folder("program");
    void* state = nullptr;
    SDL_AppResult started = startUnseen(&state, folder);
    CHECK(started == SDL_APP_CONTINUE);
    if (started == SDL_APP_CONTINUE) {
        CHECK(std::string(SDL_GetCurrentVideoDriver()) == "offscreen");
        // Any key lights the lamp, once the sound has started.
        lightTheLamp(state);
        for (int frame = 0; frame < 300; ++frame) {
            REQUIRE(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        }
        // The mouse moving and clicking is passed on as the pointer.
        SDL_Event moved = mouseAt(640.0f, 360.0f, false);
        CHECK(SDL_AppEvent(state, &moved) == SDL_APP_CONTINUE);
        SDL_Event clicked = mouseAt(320.0f, 180.0f, true);
        CHECK(SDL_AppEvent(state, &clicked) == SDL_APP_CONTINUE);
        CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        // F1 brings up the dev screen, which is drawn while its lines are
        // picked and its commands made, all but saving, and Escape takes
        // it down rather than quitting.
        const SDL_Scancode devKeys[] = {
            SDL_SCANCODE_F1,    SDL_SCANCODE_LEFT,   SDL_SCANCODE_RETURN,
            SDL_SCANCODE_DOWN,  SDL_SCANCODE_RIGHT,  SDL_SCANCODE_RETURN,
            SDL_SCANCODE_DOWN,  SDL_SCANCODE_RETURN, SDL_SCANCODE_DOWN,
            SDL_SCANCODE_ESCAPE};
        for (SDL_Scancode code : devKeys) {
            SDL_Event key = keyDown(code);
            CHECK(SDL_AppEvent(state, &key) == SDL_APP_CONTINUE);
            CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        }
        // M turns the sound off, and the frame after writes the save.
        CHECK_FALSE(folder.holds(kSaveFile));
        SDL_Event mute = keyDown(SDL_SCANCODE_M);
        CHECK(SDL_AppEvent(state, &mute) == SDL_APP_CONTINUE);
        CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        CHECK(readSave(folder.read(kSaveFile)).save.soundOff);
        // In play, Escape pauses, and on the pause screen it quits, where
        // the device allows.
        SDL_Event escape = keyDown(SDL_SCANCODE_ESCAPE);
        CHECK(SDL_AppEvent(state, &escape) == SDL_APP_CONTINUE);
        CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        CHECK(SDL_AppEvent(state, &escape) == kEscapeWhenPaused);
    }
    SDL_AppQuit(state, started);
    SDL_Quit();
}

TEST_CASE("The program's window can be any size, and each frame fits the "
          "view to it as the size changes, with black bars") {
    SaveFolder folder("sizes");
    void* state = nullptr;
    SDL_AppResult started = startUnseen(&state, folder);
    CHECK(started == SDL_APP_CONTINUE);
    SDL_Window* window = onlyWindow();
    if (started == SDL_APP_CONTINUE && window) {
        SDL_Renderer* renderer = SDL_GetRenderer(window);
        REQUIRE(renderer != nullptr);
        // Smaller than the view, wider than it, taller, twice it, and tiny.
        const int sizes[][2] = {
            {320, 180}, {1000, 300}, {200, 900}, {1280, 720}, {9, 5}};
        for (const auto& size : sizes) {
            const int w = size[0];
            const int h = size[1];
            CAPTURE(w);
            CAPTURE(h);
            REQUIRE(SDL_SetWindowSize(window, w, h));
            CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
            int shownW = 0;
            int shownH = 0;
            SDL_GetCurrentRenderOutputSize(renderer, &shownW, &shownH);
            CHECK(shownW == w);
            CHECK(shownH == h);
            SDL_Surface* drawn = SDL_RenderReadPixels(renderer, nullptr);
            REQUIRE(drawn != nullptr);
            // The view is where the layout fits it, lit around the
            // caver's lamp in its middle, with black bars beside it.
            const ViewFit fit = fitView(w, h);
            if (w >= 100) {
                CHECK(litAround(drawn, w / 2, h / 2));
            }
            if (fit.x >= 2.0f) {
                CHECK(blackAt(drawn, 0, h / 2));
                CHECK(blackAt(drawn, w - 1, h / 2));
            }
            if (fit.y >= 2.0f) {
                CHECK(blackAt(drawn, w / 2, 0));
                CHECK(blackAt(drawn, w / 2, h - 1));
            }
            SDL_DestroySurface(drawn);
        }
    }
    SDL_AppQuit(state, started);
    SDL_Quit();
}

TEST_CASE("Played as a browser allows, the program opens no speakers until "
          "a first press, never quits, and hands a record over as a "
          "download") {
    const std::vector<std::string> recordsBefore = recordsBeside();
    SaveFolder folder("browser");
    void* state = nullptr;
    SDL_AppResult started = startUnseen(&state, folder, true);
    CHECK(started == SDL_APP_CONTINUE);
    if (started == SDL_APP_CONTINUE) {
        for (int frame = 0; frame < 30; ++frame) {
            REQUIRE(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        }
        // Nothing is heard before a first press, so no speakers are open.
        CHECK(SDL_WasInit(SDL_INIT_AUDIO) == 0);
        // The pointer moving isn't a press, but a click is, and it starts
        // the sound.
        SDL_Event moved = mouseAt(20.0f, 20.0f, false);
        CHECK(SDL_AppEvent(state, &moved) == SDL_APP_CONTINUE);
        CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        CHECK(SDL_WasInit(SDL_INIT_AUDIO) == 0);
        SDL_Event clicked = mouseAt(20.0f, 20.0f, true);
        CHECK(SDL_AppEvent(state, &clicked) == SDL_APP_CONTINUE);
        CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        CHECK(SDL_WasInit(SDL_INIT_AUDIO) != 0);
        // Then a key lights the lamp, and in play Escape pauses, but on
        // the pause screen it doesn't quit, since nothing quits there.
        pressAndRun(state, SDL_SCANCODE_SPACE);
        for (int frame = 0; frame < 60; ++frame) {
            REQUIRE(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        }
        pressAndRun(state, SDL_SCANCODE_ESCAPE);
        pressAndRun(state, SDL_SCANCODE_ESCAPE);
        // The dev screen's last line hands the record so far over as a
        // download, which lands in the test's folder, and not beside the
        // program.
        CHECK(recordsIn(folder).empty());
        for (SDL_Scancode code :
             {SDL_SCANCODE_F1, SDL_SCANCODE_UP, SDL_SCANCODE_RETURN,
              SDL_SCANCODE_ESCAPE}) {
            pressAndRun(state, code);
        }
        const std::vector<std::string> records = recordsIn(folder);
        REQUIRE(records.size() == 1);
        // It's a whole record, of the lamp lit and the steps since, named
        // by its own seed and calls.
        const std::optional<Record> record =
            readRecord(folder.read(records[0]));
        REQUIRE(record.has_value());
        CHECK(record->calls.size() >= 2);
        const std::string seed = "seed-" + std::to_string(record->seed);
        const std::string calls =
            "-call-" + std::to_string(record->calls.size()) + ".txt";
        CHECK(records[0].starts_with(seed + "-step-"));
        CHECK(records[0].ends_with(calls));
    }
    SDL_AppQuit(state, started);
    SDL_Quit();
    CHECK(recordsBeside() == recordsBefore);
}

TEST_CASE("The program starts whatever its save holds, and starts with "
          "the sound as the save left it") {
    SaveFolder folder("starts");
    const std::string newer =
        "wickstand save\nversion 99.0.0\nbest 600\nwon 3\nsound on\n";
    const std::string texts[] = {"wickstand save\nversi",
                                 newer, std::string(1, '\0') + "\xff\xfe"};
    for (const std::string& text : texts) {
        folder.write(kSaveFile, text);
        void* state = nullptr;
        SDL_AppResult started = startUnseen(&state, folder);
        CHECK(started == SDL_APP_CONTINUE);
        if (started == SDL_APP_CONTINUE) {
            CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        }
        SDL_AppQuit(state, started);
        SDL_Quit();
    }
    CHECK(folder.holds("save-damaged.txt"));
    CHECK(folder.read("save-newer.txt") == newer);
    CHECK(folder.holds("save-damaged-2.txt"));

    // A save with the sound off starts the game with it off, so M turns it
    // on again.
    Save off;
    off.soundOff = true;
    folder.write(kSaveFile, writeSave(off));
    void* state = nullptr;
    SDL_AppResult started = startUnseen(&state, folder);
    CHECK(started == SDL_APP_CONTINUE);
    if (started == SDL_APP_CONTINUE) {
        SDL_Event mute = keyDown(SDL_SCANCODE_M);
        CHECK(SDL_AppEvent(state, &mute) == SDL_APP_CONTINUE);
        CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
        CHECK_FALSE(readSave(folder.read(kSaveFile)).save.soundOff);
    }
    SDL_AppQuit(state, started);
    SDL_Quit();
}
