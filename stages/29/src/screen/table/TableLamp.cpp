// How the card table draws its lamp, in the box drawBar() gives it, and
// how the lamp's Light darkens the scene, and the shade at its top and
// bottom, as TableLamp.h says.
#include "TableLamp.h"
#include <algorithm>   // std::clamp and std::min, for the Light and bands
#include <cstdint>     // std::uint8_t, for the parts of a color
#include <string>      // std::string, for the Light's words
#include "screen/Palette.h"
#include "rules/Effect.h"
#include "rules/View.h"
#include "words/Words.h"

namespace screen::table
{

namespace
{

// From the look survey's Job 4: the plate the lamp is drawn on, a little
// darker than the bar, its corners rounded, edged as a panel is, as the
// first build's is
constexpr draw::Color PLATE = {14, 12, 16, 240};
constexpr int PLATE_ROUND = 8;

// Where the plate's parts go, from its top left: the lamp, in a square
// ICON wide; the Light's words after it, in their row, over the Dark's
// label, in the bands' row; and the pips after them, PIP_WIDTH by
// PIP_HEIGHT, PIP_GAP apart, and BAND_GAP apart where the Bright begins,
// over the Dim's and the Bright's labels
constexpr int ICON_LEFT = 6;
constexpr int ICON_TOP = 4;
constexpr int ICON = 32;
constexpr int WORDS_LEFT = 44;
constexpr int WORDS_WIDTH = 100;
constexpr int LIGHT_ROW_TOP = 1;
constexpr int LIGHT_ROW = 20;
constexpr int BAND_ROW_TOP = 21;
constexpr int BAND_ROW = 18;
constexpr int PIPS_LEFT = 156;
constexpr int PIP_TOP = 5;
constexpr int PIP_WIDTH = 18;
constexpr int PIP_HEIGHT = 12;
constexpr int PIP_GAP = 3;
constexpr int BAND_GAP = 14;
constexpr int PIP_ROUND = 3;

// How many of the pips are the Dim's, from the first: those of the Light
// below where the Bright begins
constexpr int DIM_PIPS = rules::BRIGHT_LIGHT - 1;

// The pips' colors: lit in the Bright, in the lamp's color; lit in the Dim,
// a darker gold, as the first build's are; and unlit, with an edge
constexpr draw::Color DIM_PIP = {196, 158, 84};
constexpr draw::Color UNLIT_PIP = {40, 36, 34};
constexpr draw::Color UNLIT_EDGE = {84, 74, 60};

// The flame: out, as ash, and lit, from an ember at 1 to a bright gold at
// the most Light; and the glow round it, in WARMTH, which reaches
// GLOW_REACH and GLOW_EACH further for each point of Light, and is
// GLOW_ALPHA stronger for each
constexpr draw::Color ASH = {74, 66, 60};
constexpr draw::Color EMBER = {196, 84, 30};
constexpr draw::Color FLAME = {255, 232, 132};
constexpr draw::Color WARMTH = {255, 196, 96};
constexpr int GLOW_REACH = 6;
constexpr int GLOW_EACH = 2;
constexpr int GLOW_ALPHA = 17;

// The shade at the scene's top and bottom, as the first build's: from the
// bar's foot, BAR_FOOT, as drawBar() fills the bar, as dark as TOP_DARK,
// fading to nothing by TOP_CLEAR; and from nothing at the floor, FLOOR,
// deepening to BOTTOM_DARK by BOTTOM_DEEP, and as dark on to the screen's
// edge. Each is drawn in bands SHADE_STEP tall, so it deepens smoothly
constexpr int BAR_FOOT = 52;
constexpr int TOP_CLEAR = 140;
constexpr int TOP_DARK = 110;
constexpr int BOTTOM_DEEP = 620;
constexpr int BOTTOM_DARK = 170;
constexpr int SHADE_STEP = 8;

// The figures' tints, as parts of a gray: all at the most Light, and
// BRIGHT_STEP less for each point below it in the Bright; DIM_TINT at the
// top of the Dim, and DIM_STEP less for each point below it; and DARK_TINT
// in the Dark
constexpr int BRIGHT_STEP = 5;
constexpr int DIM_TINT = 150;
constexpr int DIM_STEP = 25;
constexpr int DARK_TINT = 32;

// A part of a color, this many thousandths of the way from one part to
// another
std::uint8_t between(std::uint8_t from, std::uint8_t to, int thousandths)
{
    return static_cast<std::uint8_t>(from + (to - from) * thousandths / 1000);
}

// Black, this see-through, for the shade
draw::Color shadeOf(int alpha)
{
    return {0, 0, 0, static_cast<std::uint8_t>(std::clamp(alpha, 0, 255))};
}

// Draws the lamp in this square, its flame as it is at this Light, glowing
// round it: its handle, its glass, its flame and its base, from the top, as
// the first build's lamp is drawn
void drawLampIcon(draw::Canvas& canvas, const draw::Box& icon, int light)
{
    const int s = icon.width;
    const draw::Point middle = {icon.x + s / 2, icon.y + s * 17 / 32};
    if (light > 0)
    {
        draw::Color glow = WARMTH;
        glow.a = static_cast<std::uint8_t>(GLOW_ALPHA * light);
        canvas.drawGlow(middle, GLOW_REACH + GLOW_EACH * light, glow);
    }
    const draw::Point top = {icon.x + s / 2, icon.y + s / 16};
    canvas.drawLine({icon.x + s * 11 / 32, icon.y + s * 9 / 32}, top, BRASS,
                    2);
    canvas.drawLine({icon.x + s * 21 / 32, icon.y + s * 9 / 32}, top, BRASS,
                    2);
    canvas.drawRoundedBox({icon.x + s / 4, icon.y + s * 9 / 32, s / 2,
                           s * 17 / 32},
                          s / 8, {0, 0, 0, 0}, BRASS, 2);
    canvas.drawRoundedBox({middle.x - s * 3 / 32, icon.y + s * 12 / 32,
                           s * 6 / 32, s * 11 / 32},
                          s * 3 / 32, flameColor(light), {0, 0, 0, 0}, 0);
    canvas.drawRoundedBox({icon.x + s * 6 / 32, icon.y + s * 26 / 32,
                           s * 20 / 32, s / 8},
                          s / 16, BRASS, {0, 0, 0, 0}, 0);
}

// The pip for this point of the Light, from 0, in the lamp's box: in a row,
// with a wider gap where the Bright's begin
draw::Box pipBox(const draw::Box& lamp, int point)
{
    const int gap = point >= DIM_PIPS ? BAND_GAP - PIP_GAP : 0;
    return {lamp.x + PIPS_LEFT + point * (PIP_WIDTH + PIP_GAP) + gap,
            lamp.y + PIP_TOP, PIP_WIDTH, PIP_HEIGHT};
}

// Draws a pip for each point of the Light, the first so many lit, the Dim's
// in a darker gold than the Bright's
void drawLampPips(draw::Canvas& canvas, const draw::Box& lamp, int light)
{
    for (int point = 0; point < rules::MAX_LIGHT; ++point)
    {
        const draw::Box pip = pipBox(lamp, point);
        if (point < light)
        {
            const draw::Color gold = point < DIM_PIPS ? DIM_PIP : LIGHT;
            canvas.drawRoundedBox(pip, PIP_ROUND, gold, {0, 0, 0, 0}, 0);
        }
        else
        {
            canvas.drawRoundedBox(pip, PIP_ROUND, UNLIT_PIP, UNLIT_EDGE, 1);
        }
    }
}

// Draws a band's label in this box, lit if the Light is in that band, and
// dimmed if it isn't
void drawBand(draw::Canvas& canvas, rules::Visibility band,
              rules::Visibility in, const draw::Box& box, draw::Align align)
{
    const bool lit = band == in;
    canvas.drawText(words::bandLabel(band), box, draw::TextSize::Tiny, align,
                    lit ? LIGHT : DIM,
                    lit ? draw::Weight::SemiBold : draw::Weight::Light);
}

// Draws the three bands' labels under the Light's words and the pips, the
// one this Light is in lit, and the others dimmed, from Chapter 28, so
// where the Dark begins is never a guess: the Dark's under the words, and
// the Dim's and the Bright's each under its own pips
void drawBands(draw::Canvas& canvas, const draw::Box& lamp, int light)
{
    using rules::Visibility;
    const int top = lamp.y + BAND_ROW_TOP;
    const Visibility in = visibilityOf(light);
    const draw::Box dimFirst = pipBox(lamp, 0);
    const draw::Box dimLast = pipBox(lamp, DIM_PIPS - 1);
    const draw::Box brightFirst = pipBox(lamp, DIM_PIPS);
    const draw::Box brightLast = pipBox(lamp, rules::MAX_LIGHT - 1);
    drawBand(canvas, Visibility::Dark, in,
             {lamp.x + WORDS_LEFT, top, WORDS_WIDTH, BAND_ROW},
             draw::Align::Left);
    drawBand(canvas, Visibility::Dim, in,
             {dimFirst.x, top, dimLast.x + dimLast.width - dimFirst.x,
              BAND_ROW},
             draw::Align::Center);
    drawBand(canvas, Visibility::Bright, in,
             {brightFirst.x, top,
              brightLast.x + brightLast.width - brightFirst.x, BAND_ROW},
             draw::Align::Center);
}

}

void drawShade(draw::Canvas& canvas)
{
    // Each band as dark as the shade is at its middle
    for (int y = BAR_FOOT; y < TOP_CLEAR; y += SHADE_STEP)
    {
        const int height = std::min(SHADE_STEP, TOP_CLEAR - y);
        const int middle = y + height / 2;
        canvas.fillBox({0, y, draw::SCREEN_WIDTH, height},
                       shadeOf(TOP_DARK * (TOP_CLEAR - middle) /
                               (TOP_CLEAR - BAR_FOOT)));
    }
    for (int y = FLOOR; y < BOTTOM_DEEP; y += SHADE_STEP)
    {
        const int height = std::min(SHADE_STEP, BOTTOM_DEEP - y);
        const int middle = y + height / 2;
        canvas.fillBox({0, y, draw::SCREEN_WIDTH, height},
                       shadeOf(BOTTOM_DARK * (middle - FLOOR) /
                               (BOTTOM_DEEP - FLOOR)));
    }
    canvas.fillBox({0, BOTTOM_DEEP, draw::SCREEN_WIDTH,
                    draw::SCREEN_HEIGHT - BOTTOM_DEEP},
                   shadeOf(BOTTOM_DARK));
}

void drawLamp(draw::Canvas& canvas, const Scene& scene, const draw::Box& box)
{
    // One plate: the lamp and the pips as the Light flickers, and its words
    // as it's shown, with, from Chapter 28, where each band begins under
    // them, the one it's in lit, which says what it lets you see, so the
    // Light is said alone, as in "Light 6"
    const int flickering = lightAt(scene);
    const int light = scene.shown.light;
    canvas.drawRoundedBox(box, PLATE_ROUND, PLATE, PANEL_EDGE, 2);
    drawLampIcon(canvas, {box.x + ICON_LEFT, box.y + ICON_TOP, ICON, ICON},
                 flickering);
    canvas.drawText("Light " + std::to_string(light),
                    {box.x + WORDS_LEFT, box.y + LIGHT_ROW_TOP, WORDS_WIDTH,
                     LIGHT_ROW},
                    draw::TextSize::Small, draw::Align::Left, LIGHT,
                    draw::Weight::SemiBold);
    drawLampPips(canvas, box, flickering);
    drawBands(canvas, box, light);
}

draw::Color flameColor(int light)
{
    const int kept = std::clamp(light, 0, rules::MAX_LIGHT);
    if (kept == 0)
    {
        return ASH;
    }
    const int along = (kept - 1) * 1000 / (rules::MAX_LIGHT - 1);
    return {between(EMBER.r, FLAME.r, along),
            between(EMBER.g, FLAME.g, along),
            between(EMBER.b, FLAME.b, along), 255};
}

draw::Color figureTint(int light)
{
    const int kept = std::clamp(light, 0, rules::MAX_LIGHT);
    int part = DARK_TINT;
    if (kept >= rules::BRIGHT_LIGHT)
    {
        part = 255 - BRIGHT_STEP * (rules::MAX_LIGHT - kept);
    }
    else if (kept > 0)
    {
        part = DIM_TINT - DIM_STEP * (rules::BRIGHT_LIGHT - 1 - kept);
    }
    const auto gray = static_cast<std::uint8_t>(part);
    return {gray, gray, gray, 255};
}

}
