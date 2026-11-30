// How the platform reaches the page it runs in, in the browser's build, as
// BrowserPage.h says: through the page's own script, and its local storage.
#include "BrowserPage.h"
#include <cstddef>   // std::size_t, for a text's size
#include <emscripten.h>

// The browser's build reaches the page through JavaScript, which these
// functions are written in, with Emscripten's EM_JS. Each is run on the
// main thread, and answers at once. The page's own script, from Part 4's
// review Page.js, put into the page made from Page.html, is
// Module.wickdown, which tells the page that a frame was shown, and what it
// showed. The local storage is the browser's own, which keeps text, so the
// bytes of a save are kept as the characters with the same numbers, 0 to
// 255, so that what's read back is exactly what was saved

// The helpers these functions use from Emscripten's JavaScript
EM_JS_DEPS(wickdownPage, "$UTF8ToString,$stringToUTF8");

// Tells the page's script that a frame was shown, and from Part 4's
// review, what it showed, as platform::Shows numbers it
EM_JS(void, frameShownInPage, (int shows), {
    if (Module.wickdown)
    {
        Module.wickdown.frameShown(shows);
    }
});

// The size of the text kept under this key, or -1 if there's none, or
// the storage can't be read
EM_JS(int, storedSize, (const char* key), {
    try
    {
        var text = localStorage.getItem(UTF8ToString(key));
        return text === null ? -1 : text.length;
    }
    catch (error)
    {
        return -1;
    }
});

// Copies at most this many bytes of the text under this key to bytes,
// and says how many it copied, or -1 if it couldn't read them
EM_JS(int, storedBytes, (const char* key, char* bytes, int size), {
    try
    {
        var text = localStorage.getItem(UTF8ToString(key));
        if (text === null)
        {
            return -1;
        }
        var count = Math.min(size, text.length);
        for (var at = 0; at < count; ++at)
        {
            HEAPU8[bytes + at] = text.charCodeAt(at) & 255;
        }
        return count;
    }
    catch (error)
    {
        return -1;
    }
});

// Keeps these bytes under this key, whole, and says 1, or says 0 and
// writes what went wrong into why, which holds this many bytes
EM_JS(int, storedNow, (const char* key, const char* bytes, int size,
                       char* why, int whySize), {
    var text = "";
    for (var at = 0; at < size; at += 8192)
    {
        var end = Math.min(size, at + 8192);
        text += String.fromCharCode.apply(null,
                                          HEAPU8.subarray(bytes + at,
                                                          bytes + end));
    }
    try
    {
        localStorage.setItem(UTF8ToString(key), text);
        return 1;
    }
    catch (error)
    {
        var said = error && error.name ? error.name + ": " + error.message
                                       : String(error);
        stringToUTF8(said, why, whySize);
        return 0;
    }
});

// Takes out the entry with this key, and says 1, or says 0 and writes
// what went wrong into why, which holds this many bytes
EM_JS(int, unstoredNow, (const char* key, char* why, int whySize), {
    try
    {
        localStorage.removeItem(UTF8ToString(key));
        return 1;
    }
    catch (error)
    {
        stringToUTF8(String(error), why, whySize);
        return 0;
    }
});

namespace platform::page
{

namespace
{

// The most of what went wrong that's kept, in bytes
constexpr int WHY_SIZE = 512;

}

void frameShown(Shows shows)
{
    frameShownInPage(static_cast<int>(shows));
}

std::optional<std::string> storedText(const std::string& key)
{
    const int size = storedSize(key.c_str());
    if (size < 0)
    {
        return std::nullopt;
    }
    std::string text(static_cast<std::size_t>(size), '\0');
    const int copied = storedBytes(key.c_str(), text.data(), size);
    if (copied < 0)
    {
        return std::nullopt;
    }
    text.resize(static_cast<std::size_t>(copied));
    return text;
}

std::string storeText(const std::string& key, const std::string& text)
{
    char why[WHY_SIZE] = "";
    if (storedNow(key.c_str(), text.data(), static_cast<int>(text.size()),
                  why, WHY_SIZE))
    {
        return "";
    }
    return why[0] == '\0' ? "the browser's storage wouldn't keep it" : why;
}

std::string unstoreText(const std::string& key)
{
    char why[WHY_SIZE] = "";
    if (unstoredNow(key.c_str(), why, WHY_SIZE))
    {
        return "";
    }
    return why[0] == '\0' ? "the browser's storage wouldn't let it go" : why;
}

}
