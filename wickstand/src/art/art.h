// The art: every picture and the font, drawn by code into plain images in
// memory as the game starts, so there are no image files. Each picture is
// drawn by its name, at the size the look asks for. It uses no SDL.
#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

// A picture in memory: one color for each pixel, row by row, in the byte
// order red, green, blue, alpha.
struct Image {
    int32_t w = 0;
    int32_t h = 0;
    std::vector<uint32_t> px;
};

// Packs a color into one number, in the byte order the images use.
uint32_t rgba(int32_t r, int32_t g, int32_t b, int32_t a = 255);

// Every picture the design's screen needs, each drawn by code of its own.
// The creatures, the caver, the stalagmites, the floor's dressing and the
// effects are drawn by the look from the shapes, tinted as it needs them.
enum class Picture : uint8_t {
    // The shapes, in white, for the look to tint.
    Disc,      // a filled circle with hard pixel edges, filling the picture
    Ring,      // a circle's outline, a pixel thick, filling the picture
    Glow,      // a soft glow, fading all the way out from the middle
    Pool,      // a glow that stays bright and fades only near its edge, as
               // the lamplight does
    Vignette,  // a frame, clear in the middle and solid at the edges, for
               // the red at the edges of the view
    // The tiles, each repeating without a seam.
    Floor,     // the cave floor
    Rock,      // the chamber's rock, beyond its wall
    // What lies on the floor.
    Remains,   // a lost caver's bones, its helmet and cold brass lamp
               // rolled off beside them
    Bone,      // a stray bone
    SnappedBone,  // a shorter bone, snapped at one end
    Glowcap,   // a little cluster of glowcap mushrooms, glowing teal
    // The HUD's.
    Heart,     // beside the health bar
    Spark,     // beside the spark bar
    Skull,     // beside the count of creatures felled
    // The upgrades' icons, in the order of the design's table.
    QuickHands,
    HeavyPick,
    BrightLamp,
    WideSwing,
    LongHaft,
    LightBoots,
    StoutHeart,
    Lodestone,
    HotWick,
    Backswing,
    SecondWind,
    FieldDressing,
};

// How many pictures have names.
inline constexpr int32_t kPictures = 26;

// How many of the pictures are the upgrades' icons, the last of them.
inline constexpr int32_t kIcons = 12;

// The widest and tallest a picture can be drawn, in pixels.
inline constexpr int32_t kMostPictureSide = 1024;

// Returns a picture's name for a file of it, in small letters with an
// underscore between words, such as "snapped_bone", or "" for a number
// that isn't a picture's.
const char* pictureLabel(Picture picture);

// Draws a picture at a size, filling it: an image exactly that many pixels
// wide and tall, the same every time it's drawn at that size, which at 8
// pixels or more each way shows something, not clear in every pixel. A
// side below 1 or above kMostPictureSide, or a number that isn't a
// picture's, draws nothing: an image 0 by 0.
Image drawPicture(Picture picture, int32_t width, int32_t height);

// How tall the font's letters are, in pixels: "a pixel font of capitals, 7
// pixels tall".
inline constexpr int32_t kLetterHeight = 7;

// How far apart two letters stand in a line, in pixels.
inline constexpr int32_t kLetterGap = 1;

// One letter of the font, as the look draws it: the letter, and the dark
// edge that goes round it so that it reads over anything, both in white
// for the look to tint. The edge is a pixel wider than the letter at each
// side and at the top and bottom, so it's drawn a pixel up and to the left
// of the letter.
struct Letter {
    Image ink;   // the letter, kLetterHeight tall and at least a pixel wide
    Image edge;  // its edge: 2 pixels wider than the letter and 2 taller
};

// Every character the font has a letter of its own for: the space, the
// capitals, the figures and some punctuation, as the prototype's font had.
inline constexpr char kLetters[] =
    " !\"#%&'()*+,-./0123456789:;<=>?ABCDEFGHIJKLMNOPQRSTUVWXYZ[]_";

// Says whether the font has a letter of its own for a character, which it
// does for each in kLetters, and for a small letter, whose capital it is.
bool hasLetter(char c);

// Draws the letter of the font for a character, the same every time. A
// character the font has no letter for is drawn as a question mark.
Letter drawLetter(char c);

// Returns how wide a line of text is in the font, in pixels at its own
// size: each letter's width, with kLetterGap between each two.
int32_t textWidth(std::string_view text);
