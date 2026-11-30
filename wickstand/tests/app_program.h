// Helpers for the tests of the program itself, which call main.cpp's four
// callbacks under SDL's offscreen video and dummy audio drivers, so that no
// window shows and no sound plays: SDL's events for a key and the mouse,
// starting the program with its save in a test's own folder, pressing keys
// frame by frame, and reading the records it hands over there. The app's
// tests of the program and of its pausing share them.
#pragma once

#include <doctest/doctest.h>

// SDL_main.h declares the four callbacks. The tests are built with
// SDL_MAIN_HANDLED, so it brings no main of its own.
#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "app/devices.h"
#include "app_save_folder.h"

// Returns the event SDL sends when a key goes down.
inline SDL_Event keyDown(SDL_Scancode code) {
    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = code;
    event.key.down = true;
    return event;
}

// Returns the event SDL sends when the mouse moves to a point in the
// window, or when its left button goes down there.
inline SDL_Event mouseAt(float x, float y, bool click) {
    SDL_Event event{};
    if (click) {
        event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.down = true;
        event.button.x = x;
        event.button.y = y;
    } else {
        event.type = SDL_EVENT_MOUSE_MOTION;
        event.motion.x = x;
        event.motion.y = y;
    }
    return event;
}

// Starts the program unseen and unheard, under SDL's offscreen video and
// dummy audio drivers, keeping its save, and any record it hands over as a
// download, in a test's own folder, as SDL_AppInit does given
// --save-folder and --downloads-folder on the command line, and returns
// what SDL_AppInit did. Given asBrowser, it plays as a browser allows, as
// it does given --as-browser.
inline SDL_AppResult startUnseen(void** state, const SaveFolder& folder,
                                 bool asBrowser = false) {
    // Hints set this way win over the environment, so no window can show.
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "offscreen",
                            SDL_HINT_OVERRIDE);
    SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, "dummy",
                            SDL_HINT_OVERRIDE);
    // An offscreen window ends up with SDL's software renderer anyway, so
    // it's asked for at once, without trying the graphics card's first.
    SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software",
                            SDL_HINT_OVERRIDE);
    SDL_SetMainReady();
    std::string program = "Wickstand";
    std::string option = "--save-folder";
    std::string name = folder.name();
    std::string downloads = "--downloads-folder";
    std::string downloadsName = folder.name();
    std::string browser = "--as-browser";
    char* args[] = {program.data(),       option.data(),
                    name.data(),          downloads.data(),
                    downloadsName.data(), browser.data(),
                    nullptr};
    return SDL_AppInit(state, asBrowser ? 6 : 5, args);
}

// What the program's callbacks return for Escape on the pause screen: that
// it's done, where the device it's built for can quit, and otherwise that
// it goes on, as in a browser, where only closing the tab ends the game.
inline constexpr SDL_AppResult kEscapeWhenPaused =
    kThisDevice.canQuit ? SDL_APP_SUCCESS : SDL_APP_CONTINUE;

// Hands the program a key going down, and then a frame.
inline void pressAndRun(void* state, SDL_Scancode code) {
    SDL_Event key = keyDown(code);
    CHECK(SDL_AppEvent(state, &key) == SDL_APP_CONTINUE);
    CHECK(SDL_AppIterate(state) == SDL_APP_CONTINUE);
}

// Lights the lamp with Space, after the first press that only starts the
// sound, where the device the program plays as waits for one: the one it's
// built for, or a browser's, given asBrowser.
inline void lightTheLamp(void* state, bool asBrowser = false) {
    if (asBrowser || kThisDevice.soundWaitsForPress) {
        pressAndRun(state, SDL_SCANCODE_SPACE);
    }
    pressAndRun(state, SDL_SCANCODE_SPACE);
}

// Returns the names of the records in a test's folder, by how the dev
// screen names them, in order.
inline std::vector<std::string> recordsIn(const SaveFolder& folder) {
    std::vector<std::string> names;
    const std::filesystem::path path = folder.file("");
    for (const auto& entry : std::filesystem::directory_iterator(path)) {
        const std::u8string name = entry.path().filename().u8string();
        if (name.starts_with(u8"seed-")) {
            names.emplace_back(name.begin(), name.end());
        }
    }
    std::sort(names.begin(), names.end());
    return names;
}
