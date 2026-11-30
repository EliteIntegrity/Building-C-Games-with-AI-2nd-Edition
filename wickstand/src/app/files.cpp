// The files the game writes, by SDL's own file functions, which take their
// paths in UTF-8 on every system: the dev screen's records, handed to the
// browser to download in a browser, and the save, whose folder is kept in
// the browser's storage too, in a browser.
#include "app/files.h"

#include <SDL3/SDL.h>

#include <optional>
#include <string_view>

#include "app/storage.h"
#include "look/words.h"
#include "rules/record.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/em_js.h>

// The function below is written in JavaScript, for the browser, and
// declared with C's linkage at the file's own scope, where Emscripten's
// linker finds it, so its name begins with the game's. It calls this one
// of Emscripten's own.
EM_JS_DEPS(wickstand_download, "$UTF8ToString");

// Hands a file's bytes to the browser to download under a name, by a link
// to them that's clicked at once and then taken away, as a page's own
// download button would be. The link's address is let go a minute later,
// once the browser has long since read it. Returns 1 if it was handed
// over, 0 if it couldn't be, and -1 where there's no page to download it
// from, as in Node, which runs the tests.
EM_JS(int, wickstandDownload,
      (const char* name, const char* bytes, size_t size), {
    if (typeof document === 'undefined') {
        return -1;
    }
    try {
        const file = new Blob([HEAPU8.slice(bytes, bytes + size)],
                              {type: 'text/plain'});
        const link = document.createElement('a');
        link.href = URL.createObjectURL(file);
        link.download = UTF8ToString(name);
        document.body.appendChild(link);
        link.click();
        link.remove();
        setTimeout(() => URL.revokeObjectURL(link.href), 60000);
        return 1;
    } catch (e) {
        return 0;
    }
});
#endif

namespace {

// The name SDL's folder for the user's files goes under, before the game's
// own name: its maker's, which must never change once the game is out.
constexpr char kMaker[] = "Wickstand";

// The most names a save is set aside under, from save-damaged.txt to
// save-damaged-99.txt, before the game gives up and leaves it in place.
constexpr int kMostSetAside = 99;

// Returns the path of a file in a folder, whether or not the folder's name
// ends with a separator.
std::string inFolder(const std::string& folder, const std::string& name) {
    if (!folder.empty() && folder.back() != '/' && folder.back() != '\\') {
        return folder + "/" + name;
    }
    return folder + name;
}

// Says what's at a path: nothing, a file, a folder or something else.
SDL_PathType pathType(const std::string& path) {
    SDL_PathInfo info{};
    if (!SDL_GetPathInfo(path.c_str(), &info)) {
        return SDL_PATHTYPE_NONE;
    }
    return info.type;
}

// Renames the save's file beside it, under the first free name begun by a
// word, such as save-newer.txt or save-newer-2.txt, and returns that name,
// or an empty one if it couldn't be renamed.
std::string setAside(const std::string& folder, const std::string& word) {
    for (int number = 1; number <= kMostSetAside; ++number) {
        std::string name = "save-" + word;
        if (number > 1) {
            name += "-" + std::to_string(number);
        }
        name += ".txt";
        const std::string path = inFolder(folder, name);
        if (pathType(path) != SDL_PATHTYPE_NONE) {
            continue;
        }
        const std::string save = inFolder(folder, kSaveFile);
        return SDL_RenamePath(save.c_str(), path.c_str()) ? name : "";
    }
    SDL_SetError("every name for it, up to save-%s-%d.txt, is taken",
                 word.c_str(), kMostSetAside);
    return {};
}

// Reads the latest save from its file, as another session may have left
// it: a fresh save if there's none, what could be kept of one of this
// version or an older one, or nothing if this version can't read it.
std::optional<Save> latestSave(const std::string& path) {
    const SDL_PathType type = pathType(path);
    if (type == SDL_PATHTYPE_NONE) {
        return Save{};
    }
    size_t size = 0;
    void* data = nullptr;
    if (type == SDL_PATHTYPE_FILE) {
        data = SDL_LoadFile(path.c_str(), &size);
    }
    if (!data) {
        return std::nullopt;
    }
    const SaveReading reading =
        readSave(std::string_view(static_cast<const char*>(data), size));
    SDL_free(data);
    if (reading.kind != SaveKind::Current &&
        reading.kind != SaveKind::Older) {
        return std::nullopt;
    }
    return reading.save;
}

// Says, for a message, what's wrong with a save that's set aside: that
// it's from a newer version, or how it's damaged.
std::string whatsWrong(const SaveReading& reading) {
    if (reading.kind == SaveKind::Newer) {
        return "is from version " + reading.version +
               " of the game, newer than this one, " + kGameVersion +
               ", which can't read it";
    }
    return "is damaged, since " + reading.why;
}

} // namespace

// Saves text as a file in a folder beside the game's program.
std::string saveBesideGame(const std::string& folder, const std::string& name,
                           const std::string& text) {
    const char* base = SDL_GetBasePath();
    if (!base) {
        SDL_Log("Couldn't find the game's folder: %s", SDL_GetError());
        return {};
    }
    const std::string where = std::string(base) + folder;
    if (!SDL_CreateDirectory(where.c_str())) {
        SDL_Log("Couldn't make %s: %s", where.c_str(), SDL_GetError());
        return {};
    }
    const std::string path = where + "/" + name;
    if (!SDL_SaveFile(path.c_str(), text.data(), text.size())) {
        SDL_Log("Couldn't save %s: %s", path.c_str(), SDL_GetError());
        return {};
    }
    return folder + "/" + name;
}

// Hands text to the player as a download: the browser's own, in a
// browser, and elsewhere a file in the folder that stands for downloads.
std::string handOver(const std::string& folder, const std::string& name,
                     const std::string& text) {
#ifdef __EMSCRIPTEN__
    // Node, which runs the tests, has no page to download from, so there
    // it's saved in the folder, as elsewhere.
    const int handed =
        wickstandDownload(name.c_str(), text.data(), text.size());
    if (handed > 0) {
        return name;
    }
    if (handed == 0) {
        SDL_Log("Couldn't hand %s to the browser to download", name.c_str());
        return {};
    }
#endif
    if (folder.empty()) {
        SDL_Log("There's no folder for downloads, so %s couldn't be handed "
                "over",
                name.c_str());
        return {};
    }
    const std::string path = inFolder(folder, name);
    if (!SDL_SaveFile(path.c_str(), text.data(), text.size())) {
        SDL_Log("Couldn't save %s: %s", path.c_str(), SDL_GetError());
        return {};
    }
    return name;
}

// Returns SDL's folder for the user's downloads.
std::string downloadsFolder() {
    const char* folder = SDL_GetUserFolder(SDL_FOLDER_DOWNLOADS);
    return folder ? folder : "";
}

// Returns SDL's folder for the user's files, where the save is kept.
std::string userFolder() {
    char* folder = SDL_GetPrefPath(kMaker, kGameName);
    if (!folder) {
        SDL_Log("Couldn't find a folder for the save: %s", SDL_GetError());
        return {};
    }
    std::string name = folder;
    SDL_free(folder);
    return name;
}

// Reads the save from its file in a folder, setting aside one from a newer
// version or a damaged one, so that the game always starts.
StartingSave loadSave(const std::string& folder, Store* store) {
    StartingSave start;
    if (folder.empty()) {
        SDL_Log("There's no folder for the save, so nothing will be kept "
                "this session");
        return start;
    }
    // In a browser, the folder is only in memory until it's brought back
    // from the browser's storage.
    if (!bringBackFolder(folder, store)) {
        return start;
    }
    const std::string path = inFolder(folder, kSaveFile);
    const SDL_PathType type = pathType(path);
    if (type == SDL_PATHTYPE_NONE) {
        start.writable = true;
        return start;
    }
    size_t size = 0;
    void* data = nullptr;
    if (type == SDL_PATHTYPE_FILE) {
        data = SDL_LoadFile(path.c_str(), &size);
    }
    if (!data) {
        SDL_Log("The save at %s couldn't be read, so it's left as it is, "
                "and nothing will be saved this session",
                path.c_str());
        return start;
    }
    const SaveReading reading =
        readSave(std::string_view(static_cast<const char*>(data), size));
    SDL_free(data);
    if (reading.kind == SaveKind::Current ||
        reading.kind == SaveKind::Older) {
        if (reading.kind == SaveKind::Older) {
            const std::string dropped =
                reading.dropped == 0
                    ? "all of it is kept"
                : reading.dropped == 1
                    ? "but for a line this version can't make sense of, "
                      "which is dropped"
                    : "but for " + std::to_string(reading.dropped) +
                          " lines this version can't make sense of, which "
                          "are dropped";
            SDL_Log("The save at %s is from version %s of the game, older "
                    "than this one, %s. It's read, %s, and the next save "
                    "will be this version's",
                    path.c_str(), reading.version.c_str(), kGameVersion,
                    dropped.c_str());
        }
        start.save = reading.save;
        start.writable = true;
        return start;
    }
    const std::string wrong = whatsWrong(reading);
    const std::string word =
        reading.kind == SaveKind::Newer ? "newer" : "damaged";
    const std::string asideAs = setAside(folder, word);
    if (asideAs.empty()) {
        SDL_Log("The save at %s %s. It couldn't be set aside (%s), so it's "
                "left as it is, and nothing will be saved this session",
                path.c_str(), wrong.c_str(), SDL_GetError());
        return start;
    }
    SDL_Log("The save at %s %s. It's set aside as %s, beside it, and the "
            "game starts with a fresh save",
            path.c_str(), wrong.c_str(), asideAs.c_str());
    keepFolder(folder, store);
    start.writable = true;
    return start;
}

// Writes the save to its file in a folder, by way of a file beside it,
// as this session's changes applied to the latest save.
KeptSave storeSave(const std::string& folder, const Save& before,
                   const Save& now, Store* store) {
    KeptSave kept;
    if (folder.empty()) {
        return kept;
    }
    if (!bringBackFolder(folder, store)) {
        kept.stopped = true;
        return kept;
    }
    const std::string path = inFolder(folder, kSaveFile);
    Save latest;
    if (const std::optional<Save> read = latestSave(path)) {
        latest = *read;
    } else {
        SDL_Log("The save at %s has been changed since, into one this "
                "version can't read, so it's left as it is, and nothing "
                "more will be saved this session",
                path.c_str());
        kept.stopped = true;
        return kept;
    }
    if (!SDL_CreateDirectory(folder.c_str())) {
        SDL_Log("Couldn't make %s for the save: %s", folder.c_str(),
                SDL_GetError());
        return kept;
    }
    const Save merged = mergeSave(latest, before, now);
    const std::string fresh = path + ".new";
    const std::string text = writeSave(merged);
    if (!SDL_SaveFile(fresh.c_str(), text.data(), text.size()) ||
        !SDL_RenamePath(fresh.c_str(), path.c_str())) {
        SDL_Log("Couldn't write the save, %s: %s", path.c_str(),
                SDL_GetError());
        SDL_RemovePath(fresh.c_str());
        return kept;
    }
    keepFolder(folder, store);
    kept.written = true;
    kept.save = merged;
    return kept;
}
