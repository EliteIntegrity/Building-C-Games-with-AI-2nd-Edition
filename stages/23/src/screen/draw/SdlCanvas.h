// The real canvas, which the game hands its screens: it draws with SDL's
// renderer, its text with SDL_ttf and its pictures from PNG files.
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

namespace screen::draw
{

// The real canvas, which the game hands its screens: it draws with SDL's
// renderer, in game units, as the platform's Window sets the renderer up, so
// the window scales the screen to fit; its text with SDL_ttf, in Roboto
// Mono, as Fonts opens it; and its pictures from the PNG files in its
// pictures' folder. It measures with Fonts, and wraps by the rules in
// Canvas.h with those widths, as TextWrap.h does. It can measure before it
// has a renderer, so a screen can lay out its text before the first frame,
// and it draws nothing until it has one. Its boxes, lines and text are in
// SdlCanvas.cpp, its pictures in SdlPictures.cpp, and its lamplight, which
// Lamplight.h works out, in SdlLight.cpp
class SdlCanvas final : public Canvas
{
public:
    // A canvas that measures and draws text with these fonts, and finds a
    // picture named "enemies/pale_crawler" as enemies/pale_crawler.png in
    // this folder. A picture it can't find there is missing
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
    // text it keeps ready to draw never grows without end. From playtest 4,
    // it follows the window's scale, so text is drawn at its size in the
    // window's own pixels
    void startFrame();

    // Fills the box with the color, blending it with what's under it
    void fillBox(const Box& box, Color color) override;

    // Draws the box's edges inside it, as four bars that never overlap
    void outlineBox(const Box& box, Color color, int thickness) override;

    // Draws the line as a bar this thick, with the points along its middle
    void drawLine(Point from, Point to, Color color, int thickness) override;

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

    // Draws the picture from its PNG file, or a labeled box for a missing
    // one. From playtest 4, a picture drawn smaller than its file is drawn
    // from the halving of it nearest its size in the window's pixels, so a
    // painting shrunk a long way is smooth, not rough
    void drawPicture(const std::string& name, const Box& box) override;

    // Lays the lamplight over everything drawn so far, as Lamplight.h says
    void lightScreen(int light) override;

private:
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

    // The picture with this name, loaded now if it hasn't been looked for,
    // from playtest 4 as its halvings: the whole picture first, then each
    // half the size of the one before, made with SDL's linear scaling, so
    // each pixel of one is the average of four of the one before. None if
    // it's missing. It looks once for each name, so art added while the
    // game runs shows only once the game starts again
    const std::vector<SDL_Texture*>& picture(const std::string& name);

    // Draws a missing picture as a labeled box: the box, filled and
    // outlined, with the picture's name in it, in Tiny text, wrapped to the
    // box and as many lines of it as fit
    void drawMissing(const std::string& name, const Box& box);

    // From playtest 4: sizes the fonts text is drawn with to the window's
    // scale, as the renderer's letterbox gives it, letting go of text drawn
    // at another
    void followScale();

    // Lets go of the text ready to draw, and of the pictures
    void forgetAll();

    Fonts fonts_;
    std::string pictureFolder_;
    SDL_Renderer* renderer_ = nullptr;
    std::uint64_t frame_ = 0;
    float offsetX_ = 0.0f;   // where the game's corner is, in the window's
    float offsetY_ = 0.0f;   // pixels
    std::unordered_map<std::string, ReadyText> texts_;
    std::map<std::string, std::vector<SDL_Texture*>> pictures_;   // by
                                                    // name, the halvings
};

}
