// The helpers for Chapter 21's pictures: where a picture's file is, its
// PNG header, and a recording canvas with every picture.
#pragma once
#include <string>        // std::string, for paths
#include <string_view>   // std::string_view, for pictures' names
#include "RecordingCanvas.h"

// The helpers for Chapter 21's pictures: where a picture's file is, what
// its PNG header says, as far as a test can read it without SDL, and a
// recording canvas with every picture in src/screen/Pictures.h. The game's
// pictures are in assets/pictures, which PICTURES_DIR names. What a file's
// pixels are, which needs SDL to read, the real canvas's harness checks,
// in tests/canvas/CanvasPictureFileTests.cpp

// What a PNG file's header says: whether it's a PNG at all, its size in
// pixels, and what kind of pixels it holds
struct PngHeader
{
    bool png = false;           // it starts with PNG's eight bytes, and IHDR
    int width = 0;              // from IHDR
    int height = 0;             // from IHDR
    int colorType = -1;         // IHDR's: 0 gray, 2 RGB, 3 palette, 4 gray
                                // and alpha, 6 RGB and alpha
    bool transparency = false;  // a tRNS chunk comes before the pixels
};

// The path of the file of the picture with this name, as the Canvas names
// it: assets/pictures/<name>.png
std::string picturePath(std::string_view name);

// What the header of the PNG file at this path says, or a PngHeader whose
// png is false if it can't be read or isn't a PNG
PngHeader readPngHeader(const std::string& path);

// Whether a PNG's pixels can be transparent: it has an alpha channel, or a
// tRNS chunk, which makes some colors transparent
bool canBeTransparent(const PngHeader& header);

// Gives the canvas every picture in screen::PICTURES, each with its size,
// so that each is drawn at its own shape, as the game draws it
void giveEveryPicture(screen::draw::RecordingCanvas& canvas);
