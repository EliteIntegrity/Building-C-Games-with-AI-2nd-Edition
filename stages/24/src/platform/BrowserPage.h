// The page the game runs in, in the browser's build, from Chapter 24: what
// the platform's own files ask of it, which only the browser's build has.
#pragma once
#include <optional>  // std::optional, for an entry that isn't there
#include <string>    // std::string, for keys, text and what went wrong

namespace platform::page
{

// From Chapter 24, the page that the browser's build runs in, which
// BrowserPage.cpp reaches through the page's own script, made from
// Page.html. Only the platform's browser side includes this, as
// docs/WEB.md says, and every file that does includes it only where
// Emscripten builds it, since a build for Windows has no page

// Tells the page that a frame has been shown, after each one: the first
// is the title's, as docs/WEB.md says, so the page puts away how far the
// download has got, and from then on fetches what comes later
void frameShown();

// The text kept in the page's local storage under this key, byte for
// byte, or nothing if there's none, or the storage can't be read
std::optional<std::string> storedText(const std::string& key);

// Keeps this text under this key in the page's local storage, whole, in
// place of what was there. Returns "" if it was kept, or else what went
// wrong, leaving what was there before as it was
std::string storeText(const std::string& key, const std::string& text);

// Takes the entry with this key out of the page's local storage. Returns
// "" if it's gone, or what went wrong
std::string unstoreText(const std::string& key);

}
