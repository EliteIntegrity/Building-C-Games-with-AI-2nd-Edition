#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <string_view>
#include <vector>

// A color with channels from 0 to 1, the form SDL's geometry calls take.
using Color = SDL_FColor;

// Makes a color from 0-255 channels and an alpha from 0 to 1.
constexpr Color rgb(int r, int g, int b, float a = 1.0f)
{
    return {r / 255.0f, g / 255.0f, b / 255.0f, a};
}

// Blends from color a (t = 0) to color b (t = 1).
Color mix(Color a, Color b, float t);

// Returns the color with its alpha multiplied by f.
Color fade(Color c, float f);

// Returns the color with its brightness multiplied by f.
Color shade(Color c, float f);

// Where text sits against the x it is drawn at.
enum class Align { Left, Center, Right };

// Draws smooth-edged shapes and text through a frame that can be moved,
// turned and scaled, batching everything into SDL_RenderGeometry calls.
class Canvas {
public:
    // Makes a canvas that draws with the given renderer.
    explicit Canvas(SDL_Renderer* renderer);

    // Says how many real pixels one game unit covers, so edges stay sharp.
    void setPixelScale(float pixelsPerUnit);
    // Sends everything drawn so far to the renderer.
    void flush();

    // Saves the current frame so that pop() can bring it back.
    void push();
    // Brings back the frame saved by the matching push().
    void pop();
    // Moves the frame's origin.
    void translate(float x, float y);
    // Turns the frame around its origin, clockwise, in radians.
    void rotate(float radians);
    // Grows or shrinks the frame around its origin.
    void scale(float s);

    // Switches between painting over things and adding light to them.
    void setAdditive(bool additive);

    // Fills a rectangle with a top-to-bottom gradient.
    void rect(float x, float y, float w, float h, Color top, Color bottom);
    // Fills a rectangle with rounded corners and a top-to-bottom gradient.
    void roundRect(float x, float y, float w, float h, float radius,
                   Color top, Color bottom);
    // Paints a soft shadow or glow that fades out around a rounded
    // rectangle.
    void softRect(float x, float y, float w, float h, float radius,
                  float spread, Color c);
    // Fills an ellipse with a top-to-bottom gradient.
    void ellipse(float cx, float cy, float rx, float ry, Color top,
                 Color bottom);
    // Fills a circle with one color.
    void circle(float cx, float cy, float r, Color c);
    // Paints light or shadow that fades from c at the middle to nothing at
    // the edge of an ellipse.
    void glow(float cx, float cy, float rx, float ry, Color c);
    // Fills the band between two ellipses, fading from one color to another.
    void band(float cx, float cy, float rx0, float ry0, float rx1, float ry1,
              Color inner, Color outer);
    // Fills a convex polygon with a top-to-bottom gradient.
    void polygon(const SDL_FPoint* points, int count, Color top,
                 Color bottom);
    // Fills a convex polygon with one color.
    void polygon(const SDL_FPoint* points, int count, Color c);
    // Fills a shape whose whole outline can be seen from the hub point.
    void fan(SDL_FPoint hub, const SDL_FPoint* points, int count, Color c);
    // Draws a thick line with rounded ends.
    void line(float x0, float y0, float x1, float y1, float width, Color c);
    // Draws thick joined lines with rounded ends and corners.
    void polyline(const SDL_FPoint* points, int count, float width, Color c);
    // Draws part of a circle's outline between two angles in radians.
    void arc(float cx, float cy, float r, float from, float to, float width,
             Color c);
    // Draws text in capitals, centered on y; size is a capital's height and
    // weight is the stroke width as a share of it.
    void text(std::string_view s, float x, float y, float size, Color c,
              Align align = Align::Left, float weight = 0.13f);
    // Returns how wide text would be at the given size.
    float textWidth(std::string_view s, float size) const;
    // Splits text into lines no wider than maxWidth, breaking at spaces
    // and at '\n'.
    std::vector<std::string> wrap(std::string_view s, float size,
                                  float maxWidth) const;

    // Adds a vertex in the current frame and returns its number.
    int addVertex(float x, float y, Color c);
    // Adds a triangle made from three vertex numbers.
    void addTriangle(int a, int b, int c);

private:
    // A 2D frame: a point (x, y) lands at (a x + c y + tx, b x + d y + ty).
    struct Frame {
        float a = 1.0f;
        float b = 0.0f;
        float c = 0.0f;
        float d = 1.0f;
        float tx = 0.0f;
        float ty = 0.0f;
    };

    // Maps a point from the current frame to the screen.
    SDL_FPoint map(float x, float y) const;
    // How many screen units one unit of the current frame covers.
    float frameScale() const;
    // How many sides a circle of this radius needs to look round.
    int segmentsFor(float radius) const;
    // Adds a vertex already in screen units and returns its number.
    int vertexAt(SDL_FPoint p, Color c);
    // Adds a polygon corner, mapped to the screen, unless it repeats the
    // one before.
    void addPoint(float x, float y, Color c);
    // Fills a polygon given in screen units, with a color for each corner
    // and a soft edge one pixel wide; the hub, if given, replaces the
    // middle point that the fill fans out from.
    void fill(const SDL_FPoint* p, const Color* colors, int count,
              const SDL_FPoint* hub);
    // Draws a thick line through points given in screen units.
    void stroke(const SDL_FPoint* p, int count, float width, Color c);
    // Returns space for count points in screen units, for building a line.
    SDL_FPoint* room(int count);
    // Draws a stretch of line that has no sharp corners in it.
    void strokeRun(const SDL_FPoint* p, int count, float core, float outer,
                   Color c, bool loop, bool capStart, bool capEnd);
    // Draws a round end pointing along dir, or a whole dot if full is true.
    void cap(SDL_FPoint at, SDL_FPoint dir, float core, float outer, Color c,
             bool full);

    SDL_Renderer* renderer_;
    std::vector<SDL_Vertex> vertices_;
    std::vector<int> indices_;
    int vertexCount_ = 0;
    int indexCount_ = 0;
    std::vector<Frame> saved_;
    std::vector<SDL_FPoint> points_;
    std::vector<Color> colors_;
    std::vector<SDL_FPoint> mapped_;
    std::vector<SDL_FPoint> clean_;
    std::vector<int> corners_;
    Frame frame_;
    float pixel_ = 1.0f;
    bool additive_ = false;
};
