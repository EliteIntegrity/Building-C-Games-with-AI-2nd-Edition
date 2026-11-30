// The helpers for Chapter 24's tests of the browser's build: the pictures'
// copies for the browser, and small pages for the measuring script.
#pragma once
#include <cstddef>       // std::size_t, for a file's size
#include <string>        // std::string, for paths and what was said
#include <string_view>   // std::string_view, for pictures' names
#include <vector>        // std::vector, for a picture's copies
#include "screen/Pictures.h"

// The helpers for Chapter 24's tests, as docs/WEB.md has them. The copies
// are in assets/web/pictures, which WEB_PICTURES_DIR names, and the
// measuring script is tests/CheckDownload.cmake, which DOWNLOAD_CHECK
// names, run by the CMake that CMAKE_PROGRAM names, on pages made in
// DOWNLOAD_WORK_DIR, in the build folder

// The forms a copy may be in, by their files' endings: PNG, WebP and JPEG,
// which every browser decodes itself
constexpr std::string_view COPY_ENDINGS[] = {".png", ".webp", ".jpg"};

// A size in pixels
struct Size
{
    int width = 0;
    int height = 0;
};

// What a copy's file says of itself, as far as a test can read it without
// decoding it: its form, its size and whether it can be transparent
struct CopyHeader
{
    std::string form;    // "png", "webp" or "jpg", or "" if it's none
    Size size;           // its width and height in pixels
    bool alpha = false;  // it has an alpha channel, or PNG's tRNS
};

// The size of a picture's copy, as docs/WEB.md's table gives it: half the
// picture's width and height, but the title's and the caves', which fill
// the screen, at the game's own 1280 by 720
Size copySize(const screen::Picture& picture);

// The folder of the pictures' copies for the browser
std::string copiesFolder();

// The paths of the copies of the picture with this name that are there,
// in any of the forms: one, for a picture that has its copy
std::vector<std::string> copiesOf(std::string_view name);

// What the file at this path says of itself, read as a PNG, a WebP or a
// JPEG, by its first bytes, or a CopyHeader whose form is "" if it's none
CopyHeader readCopyHeader(const std::string& path);

// The folder for one case's page, by this name, in the build folder, made
// empty and returned as a path with forward slashes
std::string freshPage(const std::string& name);

// Writes a file of this many bytes at this path inside the page's folder,
// making its folders: bytes that don't shrink when gzip compresses them, as
// a picture's or a sound's don't, from this seed
void writeUnshrinkable(const std::string& page, const std::string& file,
                       std::size_t bytes, unsigned seed);

// Writes a file of this many zero bytes at this path inside the page's
// folder, making its folders, which gzip shrinks to almost nothing
void writeZeros(const std::string& page, const std::string& file,
                std::size_t bytes);

// What the measuring script did with a page: the code it exited with, and
// everything it said, on its output and its errors together
struct Measured
{
    int code = -1;
    std::string said;
};

// Runs the measuring script on this folder, with this limit in bytes, or
// with none given, so it uses its own, if most is negative
Measured measure(const std::string& page, long long most = -1);

// The download that the script said the title needs, from its line "The
// title's download is N bytes, ...", or -1 if it said none
long long reportedBytes(const Measured& measured);

// The limit that the script said, from that line's "of at most M" or "more
// than M", or -1 if it said none
long long reportedLimit(const Measured& measured);

// Whether the script passed the page: it exited with 0, saying the title's
// download is no more than its limit
bool passed(const Measured& measured);

// Whether the script failed the page for being over its limit: it exited
// with something other than 0, saying the download is more than its limit
bool over(const Measured& measured);
