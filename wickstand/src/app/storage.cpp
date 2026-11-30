// The browser's storage for the save's folder: the folder packed as text
// and unpacked again, which any build can do, and that text kept in a
// store under the folder's own path, which names the game's maker and the
// game, so that no other game on the same site shares it: in a browser,
// its local storage, shared by every tab of the game on the site.
// Elsewhere files last by themselves, so there's no store.
#include "app/storage.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <utility>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten/em_js.h>

// The three functions below are written in JavaScript, for the browser.
// Each is declared with C's linkage at the file's own scope, where
// Emscripten's linker finds it, so each name begins with the game's. They
// call these three of Emscripten's own.
EM_JS_DEPS(wickstand_storage,
           "$UTF8ToString,$stringToNewUTF8,$lengthBytesUTF8");

// Says whether the browser's local storage can be reached, which it can't
// where the player has turned it off.
EM_JS(int, wickstandStorageReached, (), {
    try {
        return localStorage ? 1 : 0;
    } catch (e) {
        return 0;
    }
});

// Returns the text the browser's local storage keeps under a key, to be
// freed with free(), with how many bytes it takes put where length points,
// since the text may hold a 0, which would end it early as C reads it, or
// null if it keeps none there.
EM_JS(char*, wickstandStoredText, (const char* key, int* length), {
    try {
        const text = localStorage.getItem(UTF8ToString(key));
        if (text === null) {
            return 0;
        }
        HEAP32[length >> 2] = lengthBytesUTF8(text);
        return stringToNewUTF8(text);
    } catch (e) {
        return 0;
    }
});

// Keeps text in the browser's local storage under a key, and says whether
// it could, which it can't where the storage is full or turned off.
EM_JS(int, wickstandStoreText, (const char* key, const char* text), {
    try {
        localStorage.setItem(UTF8ToString(key), UTF8ToString(text));
        return 1;
    } catch (e) {
        return 0;
    }
});

#endif

namespace {

// A pack's first line, which names it, with the number of its form.
constexpr std::string_view kPackHeading = "wickstand folder 1\n";

// The hexadecimal digits, by their values.
constexpr char kDigits[] = "0123456789abcdef";

// Returns the path of a file in a folder, whether or not the folder's name
// ends with a separator.
std::string pathIn(const std::string& folder, const std::string& name) {
    if (!folder.empty() && folder.back() != '/' && folder.back() != '\\') {
        return folder + "/" + name;
    }
    return folder + name;
}

// Writes bytes in hexadecimal, two digits to a byte.
std::string toHex(std::string_view bytes) {
    std::string hex;
    hex.reserve(bytes.size() * 2);
    for (char c : bytes) {
        const auto byte = static_cast<unsigned char>(c);
        hex += kDigits[byte >> 4];
        hex += kDigits[byte & 0x0f];
    }
    return hex;
}

// Returns a hexadecimal digit's value, or -1 for anything else.
int digitValue(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return -1;
}

// Reads bytes written in hexadecimal, and says whether they were: an even
// count of digits, and nothing else.
bool fromHex(std::string_view hex, std::string& bytes) {
    if (hex.size() % 2 != 0) {
        return false;
    }
    bytes.clear();
    for (size_t i = 0; i < hex.size(); i += 2) {
        const int high = digitValue(hex[i]);
        const int low = digitValue(hex[i + 1]);
        if (high < 0 || low < 0) {
            return false;
        }
        bytes += static_cast<char>(high * 16 + low);
    }
    return true;
}

// Says whether a name is a file's own, in its folder, rather than a path
// that could reach outside it.
bool plainName(const std::string& name) {
    constexpr std::string_view kSeparators("/\\:\0", 4);
    return !name.empty() && name != "." && name != ".." &&
           name.find_first_of(kSeparators) == std::string::npos;
}

// Adds a name SDL found in a folder to a list of names, and goes on.
SDL_EnumerationResult SDLCALL addName(void* names, const char*,
                                      const char* name) {
    static_cast<std::vector<std::string>*>(names)->push_back(name);
    return SDL_ENUM_CONTINUE;
}

// The files a pack holds, each a name and its bytes, in the pack's order.
using Files = std::vector<std::pair<std::string, std::string>>;

// Says whether a pack's files hold one by a name.
bool holds(const Files& files, const std::string& name) {
    for (const auto& file : files) {
        if (file.first == name) {
            return true;
        }
    }
    return false;
}

// Reads the whole of a pack, as packFolder makes one, and gives its files,
// or nothing if any of it isn't: a pack with no first line naming it, a
// line that isn't a name and bytes in hexadecimal, a name that could reach
// outside its folder, or a name given twice, which no pack holds.
std::optional<Files> readPack(std::string_view packed) {
    if (!packed.starts_with(kPackHeading)) {
        return std::nullopt;
    }
    Files files;
    std::string_view rest = packed.substr(kPackHeading.size());
    while (!rest.empty()) {
        const size_t end = rest.find('\n');
        const size_t gap = rest.substr(0, end).find(' ');
        if (end == std::string_view::npos || gap == std::string_view::npos) {
            return std::nullopt;
        }
        std::string name;
        std::string bytes;
        if (!fromHex(rest.substr(0, gap), name) ||
            !fromHex(rest.substr(gap + 1, end - gap - 1), bytes) ||
            !plainName(name) || holds(files, name)) {
            return std::nullopt;
        }
        files.emplace_back(std::move(name), std::move(bytes));
        rest.remove_prefix(end + 1);
    }
    return files;
}

// Writes the files of a pack into a folder, made if it isn't there yet,
// and says whether it could.
bool writeFiles(const std::string& folder, const Files& files) {
    if (!files.empty() && !SDL_CreateDirectory(folder.c_str())) {
        SDL_Log("Couldn't make %s: %s", folder.c_str(), SDL_GetError());
        return false;
    }
    for (const auto& [name, bytes] : files) {
        const std::string path = pathIn(folder, name);
        if (!SDL_SaveFile(path.c_str(), bytes.data(), bytes.size())) {
            SDL_Log("Couldn't write %s: %s", path.c_str(), SDL_GetError());
            return false;
        }
    }
    return true;
}

// Removes each file from a folder that a pack doesn't hold, as when
// another tab has set a save aside, renaming it, since the pack is the
// latest that's kept.
void removeOthers(const std::string& folder, const Files& files) {
    std::vector<std::string> names;
    SDL_EnumerateDirectory(folder.c_str(), addName, &names);
    for (const std::string& name : names) {
        const std::string path = pathIn(folder, name);
        SDL_PathInfo info{};
        if (!holds(files, name) && SDL_GetPathInfo(path.c_str(), &info) &&
            info.type == SDL_PATHTYPE_FILE) {
            SDL_RemovePath(path.c_str());
        }
    }
}

#ifdef __EMSCRIPTEN__
// The browser's local storage, as a store of text.
class BrowserStore final : public Store {
public:
    // Says whether the browser's local storage can be reached.
    bool reached() const override { return wickstandStorageReached() != 0; }

    // Returns the whole of the text kept under a key, if any.
    std::optional<std::string> text(const std::string& key) const override {
        int length = 0;
        char* text = wickstandStoredText(key.c_str(), &length);
        if (!text) {
            return std::nullopt;
        }
        std::string whole(text, static_cast<size_t>(length));
        std::free(text);
        return whole;
    }

    // Keeps text under a key, and says whether it could.
    bool keep(const std::string& key, const std::string& text) override {
        return wickstandStoreText(key.c_str(), text.c_str()) != 0;
    }
};
#endif

} // namespace

// Returns the browser's local storage in a browser, and nothing elsewhere.
Store* browserStore() {
#ifdef __EMSCRIPTEN__
    static BrowserStore store;
    return &store;
#else
    return nullptr;
#endif
}

// Packs every file in a folder into plain text.
std::string packFolder(const std::string& folder) {
    std::vector<std::string> names;
    SDL_EnumerateDirectory(folder.c_str(), addName, &names);
    std::sort(names.begin(), names.end());
    std::string packed(kPackHeading);
    for (const std::string& name : names) {
        const std::string path = pathIn(folder, name);
        SDL_PathInfo info{};
        if (!plainName(name) || !SDL_GetPathInfo(path.c_str(), &info) ||
            info.type != SDL_PATHTYPE_FILE) {
            continue;
        }
        size_t size = 0;
        void* data = SDL_LoadFile(path.c_str(), &size);
        if (!data) {
            SDL_Log("Couldn't read %s to keep it: %s", path.c_str(),
                    SDL_GetError());
            continue;
        }
        packed += toHex(name) + " " +
                  toHex(std::string_view(static_cast<char*>(data), size)) +
                  "\n";
        SDL_free(data);
    }
    return packed;
}

// Unpacks a pack into a folder, once it has read the whole of it.
bool unpackFolder(const std::string& folder, std::string_view packed) {
    const std::optional<Files> files = readPack(packed);
    return files && writeFiles(folder, *files);
}

// Brings the save's folder back from a store, to hold just what it keeps.
bool bringBackFolder(const std::string& folder, Store* store) {
    if (!store) {
        return true;
    }
    if (!store->reached()) {
        SDL_Log("The browser's storage can't be reached, so nothing will be "
                "kept after this session");
        return true;
    }
    const std::optional<std::string> text = store->text(folder);
    if (!text) {
        return true;
    }
    const std::optional<Files> files = readPack(*text);
    if (!files) {
        SDL_Log("What the browser keeps for %s couldn't be read, so it's "
                "left as it is, and nothing more will be saved this session",
                folder.c_str());
        return false;
    }
    removeOthers(folder, *files);
    return writeFiles(folder, *files);
}

// Keeps the save's folder in a store, where there's one.
void keepFolder(const std::string& folder, Store* store) {
    if (store && !store->keep(folder, packFolder(folder))) {
        SDL_Log("Couldn't keep %s in the browser's storage, so it will be "
                "lost when the page closes",
                folder.c_str());
    }
}
