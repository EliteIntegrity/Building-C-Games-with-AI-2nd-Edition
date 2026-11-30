// The real canvas, which the game hands its screens: it draws with SDL's
// renderer, its text with SDL_ttf and its pictures as the assets give them.
#pragma once
#include <cstdint>        // std::uint64_t, for counting frames
#include <map>            // std::map, for the pictures by name
#include <string>         // std::string, for text and names
#include <unordered_map>  // std::unordered_map, for the text drawn lately
#include <vector>         // std::vector, for spans and lines
#include "Canvas.h"
#include "Fonts.h"

// SDL's renderer and texture, which only the canvas's own files need whole
struct SDL_Renderer;
struct SDL_Texture;
struct SDL_FRect;

namespace screen::draw
{

// From Chapter 24: how many frames in a row the real canvas keeps a picture
// it doesn't draw, as docs/WEB.md says, about ten seconds at 60 frames a
// second. One not drawn in any of them is let go, and read again if it's
// drawn after
constexpr std::uint64_t PICTURE_FRAMES = 600;

// The real canvas, which the game hands its screens: it draws with SDL's
// renderer, in game units, as the platform's Window sets the renderer up, so
// the window scales the screen to fit; its text with SDL_ttf, in Roboto
// Mono, as Fonts opens it; and its pictures from its pictures' folder, as
// platform::loadPicture() gives them, from Chapter 24 keeping each only
// while it's drawn. It measures with Fonts, and wraps by the rules in
// Canvas.h with those widths, as TextWrap.h does. It can measure before it
// has a renderer, so a screen can lay out its text before the first frame,
// and it draws nothing until it has one. Its boxes, lines and text are in
// SdlCanvas.cpp, its pictures in SdlPictures.cpp, and its lamplight, which
// Lamplight.h works out, in SdlLight.cpp. From Chapter 28, it turns what
// it draws, as Canvas.h says, in SdlTurn.cpp. From Chapter 29, its rounded
// boxes and glows are in SdlShapes.cpp, and its tinted pictures with the
// rest of its pictures, each drawn in one of SDL's draws
class SdlCanvas final : public Canvas
{
public:
    // A canvas that measures and draws text with these fonts, and finds a
    // picture named "enemies/pale_crawler" in this folder, as
    // <folder>/enemies/pale_crawler, which platform::loadPicture() reads,
    // from its PNG on Windows. A picture it can't load is missing
    SdlCanvas(Fonts fonts, std::string pictureFolder);

    // Lets go of everything it made with its renderer
    ~SdlCanvas() override;

    // A canvas owns what it made with its renderer, so it can't be copied
    SdlCanvas(const SdlCanvas&) = delete;
    SdlCanvas& operator=(const SdlCanvas&) = delete;

    // Draws from now on with this renderer, which draws in game units: the
    // window's, or a test's, on a surface of the screen's size. It lets go
    // of what it made with any renderer before. The renderer must outlive
    // the canvas, or be replaced with another first
    void attach(SDL_Renderer* renderer);

    // Starts a frame. Text it hasn't drawn for a while is let go of, so the
    // text it keeps ready to draw never grows without end, and from Chapter
    // 24, so is a picture it hasn't drawn in any of the PICTURE_FRAMES
    // frames before this one. From playtest 4, it follows the window's
    // scale, so text is drawn at its size in the window's own pixels
    void startFrame();

    // Fills the box with the color, blending it with what's under it
    void fillBox(const Box& box, Color color) override;

    // Draws the box's edges inside it, as four bars that never overlap
    void outlineBox(const Box& box, Color color, int thickness) override;

    // Draws the line as a bar this thick, with the points along its middle
    void drawLine(Point from, Point to, Color color, int thickness) override;

    // From Chapter 29: fills the box and draws its edge, its corners
    // rounded, as Canvas.h says, in one mesh of triangles, the fill's
    // first, drawn in one of SDL's draws: its curves smoothed over a pixel
    // of the window, and its sides sharp, or smoothed too when it's turned.
    // An edge with all its alpha hides the fill under it, so then the fill
    // stops under it, and none of it shows past the edge's smoothed rim.
    // With no radius, it's fillBox() and then outlineBox()
    void drawRoundedBox(const Box& box, int radius, Color fill, Color edge,
                        int thickness) override;

    // From Chapter 29: draws a glow, its middle the color and fading to
    // nothing at its radius, as Canvas.h says, in one of SDL's draws: a
    // picture of its fall, made once for each renderer, stretched over the
    // square that the glow reaches across, and tinted by its color
    void drawGlow(Point middle, int radius, Color color) override;

    // From the look survey's seams: draws a glow as drawGlow() does, but
    // with SDL's adding blend, so its light is added to what's under it, as
    // Canvas.h says
    void addGlow(Point middle, int radius, Color color) override;

    // Draws the text with SDL_ttf, in the box as Canvas.h says
    void drawText(const std::string& text, const Box& box, TextSize size,
                  Align align, Color color, Weight weight) override;

    // Draws each span after the one before it, the line placed as a whole
    void drawSpans(const std::vector<Span>& spans, const Box& box,
                   TextSize size, Align align) override;

    // How wide the text is, as its font measures it
    int lineWidth(const std::string& text, TextSize size,
                  Weight weight) const override;

    // Its spans' widths, each in its weight, added together
    int lineWidth(const std::vector<Span>& spans,
                  TextSize size) const override;

    // The font's line skip at this size
    int lineHeight(TextSize size) const override;

    // The lines the text takes, by the rules in Canvas.h, at its fonts'
    // widths
    std::vector<std::string> wrapText(const std::string& text, int width,
                                      TextSize size,
                                      Weight weight) const override;

    // The lines the spans take, by the rules in Canvas.h, at its fonts'
    // widths
    std::vector<std::vector<Span>> wrapSpans(const std::vector<Span>& spans,
                                             int width,
                                             TextSize size) const override;

    // Draws the picture, as platform::loadPicture() gives it, or a labeled
    // box for a missing one, which from Chapter 24 it tries to load again
    // in the next frame it's drawn in. From playtest 4, a picture drawn
    // smaller than its file is drawn from the halving of it nearest its
    // size in the window's pixels, so a painting shrunk a long way is
    // smooth, not rough
    void drawPicture(const std::string& name, const Box& box) override;

    // From Chapter 29: draws the picture tinted by the color, as Canvas.h
    // says, in one of SDL's draws, as the picture is drawn untinted:
    // through its texture's color and alpha mods, set before every draw
    // from it, or turned, through its corners' colors, which SDL's
    // triangles take
    void drawPicture(const std::string& name, const Box& box,
                     Color tint) override;

    // Lays the lamplight over everything drawn so far, as Lamplight.h says,
    // never turned, since it covers the whole screen
    void lightScreen(int light) override;

    // From Chapter 28: turns everything drawn from now until the matching
    // unturn() about this point, by this many thousandths of a radian,
    // clockwise on the screen, inside the turns begun before it, as
    // Canvas.h says
    void turn(Point about, int thousandths) override;

    // From Chapter 28: ends the latest turn()
    void unturn() override;

private:
    // From Chapter 28: how what's drawn is turned now, by every turn begun
    // and not yet ended: a point drawn at (x, y) lands at (a x + b y + x0,
    // c x + d y + y0), and everything drawn is turned by degrees, clockwise
    struct Turned
    {
        float a = 1.0f;
        float b = 0.0f;
        float c = 0.0f;
        float d = 1.0f;
        float x0 = 0.0f;
        float y0 = 0.0f;
        float degrees = 0.0f;
    };

    // From Chapter 28: the turn now, or nullptr while nothing is turned
    const Turned* turned() const;

    // From Chapter 28: fills the box, turned as turned() says, its edges
    // smoothed over a pixel of the window, as SDL's rectangles needn't be
    void fillTurned(const Box& box, Color color);

    // From Chapter 28: outlines the box inside its edges, this many units
    // thick, turned as turned() says, its edges smoothed as fillTurned()'s
    void outlineTurned(const Box& box, Color color, int thickness);

    // From Chapter 28: draws the texture into this rectangle, in game
    // units, turned as turned() says, about where its middle lands. From
    // the fan's seams, a picture's is smoothed, its edges fading over a
    // pixel of the window, as a turned box's do, since a painting fills
    // its rectangle to its edges, where text never reaches them. From
    // Chapter 29, a picture's is tinted by the tint, where text's color is
    // in its texture's mods already
    void drawTurned(SDL_Texture* texture, const SDL_FRect& where,
                    bool smoothed, Color tint = {255, 255, 255, 255});

    // A line of text it has drawn lately, ready to draw again: white, so it
    // can be drawn in any color, as wide and tall as its font drew it, in
    // the window's pixels
    struct ReadyText
    {
        SDL_Texture* texture = nullptr;
        int width = 0;
        int height = 0;
        std::uint64_t lastFrame = 0;   // the last frame it was drawn in
    };

    // The text, ready to draw, made now if it isn't ready yet, or nullptr if
    // SDL_ttf can't draw it, or there's no renderer
    const ReadyText* readyText(const std::string& text, TextSize size,
                               Weight weight);

    // Draws the line of text with its left edge at x, with the top of its
    // line at y
    void drawLineOfText(const std::string& text, int x, int y, TextSize size,
                        Color color, Weight weight);

    // Where a line this wide goes across this box, as the Align says, and
    // where the top of a line at this size goes down it, in the middle
    int leftOf(const Box& box, int width, Align align) const;
    int topOf(const Box& box, TextSize size) const;

    // A picture it has drawn lately, from Chapter 24: its halvings, none
    // for one it couldn't load, and the last frame it was drawn in
    struct ReadyPicture
    {
        std::vector<SDL_Texture*> halvings;
        std::uint64_t lastFrame = 0;
    };

    // The picture with this name, as its halvings, none if it's missing,
    // marked as drawn in this frame. It's loaded now if it isn't held, and
    // from Chapter 24, loaded again if it was missing, once a frame, so a
    // picture that comes late, or a file put in its place, is drawn from
    // the next frame it's drawn in
    const std::vector<SDL_Texture*>& picture(const std::string& name);

    // The picture with this name, read through platform::loadPicture(), as
    // its halvings, from playtest 4: the whole picture first, then each
    // half the size of the one before, made with SDL's linear scaling, so
    // each pixel of one is the average of four of the one before. None if
    // it can't be loaded, as when it isn't ready, or isn't there
    std::vector<SDL_Texture*> loadHalvings(const std::string& name);

    // From Chapter 24: lets go of every picture not drawn in any of the
    // PICTURE_FRAMES frames before this one, with all its halvings, so
    // what the canvas holds is what's been shown lately, and no more
    void letGoOfPictures();

    // Draws a missing picture as a labeled box: the box, filled and
    // outlined, with the picture's name in it, in Tiny text, wrapped to the
    // box and as many lines of it as fit
    void drawMissing(const std::string& name, const Box& box);

    // From playtest 4: sizes the fonts text is drawn with to the window's
    // scale, as the renderer's letterbox gives it, letting go of text drawn
    // at another
    void followScale();

    // Lets go of the text ready to draw, and of the pictures, from Chapter
    // 29 the glow's among them
    void forgetAll();

    // From the look survey's seams: draws a glow as drawGlow() says, its
    // picture of its fall stretched over its square and tinted by its
    // color, or if it adds its light, as addGlow() says, with SDL's adding
    // blend
    void glow(Point middle, int radius, Color color, bool adds);

    Fonts fonts_;
    std::string pictureFolder_;
    SDL_Renderer* renderer_ = nullptr;
    std::uint64_t frame_ = 0;
    float offsetX_ = 0.0f;   // where the game's corner is, in the window's
    float offsetY_ = 0.0f;   // pixels
    std::unordered_map<std::string, ReadyText> texts_;
    std::map<std::string, ReadyPicture> pictures_;   // by name
    std::vector<Turned> turns_;   // from Chapter 28: each turn now, the
                                  // latest last, inside those before it
    SDL_Texture* glow_ = nullptr;   // from Chapter 29: a glow's fall, made
                                    // the first time one is drawn
};

}
