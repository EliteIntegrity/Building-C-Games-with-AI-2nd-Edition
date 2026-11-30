#include "canvas.h"

#include "font.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float pi = 3.14159265f;

// Returns how long a vector is.
float length(SDL_FPoint v)
{
    return std::sqrt(v.x * v.x + v.y * v.y);
}

// Returns the vector from a to b.
SDL_FPoint between(SDL_FPoint a, SDL_FPoint b)
{
    return {b.x - a.x, b.y - a.y};
}

// Returns a vector one unit long pointing the same way, or zero.
SDL_FPoint unit(SDL_FPoint v)
{
    const float len = length(v);
    if (len < 1e-6f) {
        return {0.0f, 0.0f};
    }
    return {v.x / len, v.y / len};
}

// Returns the dot product of two vectors.
float dot(SDL_FPoint a, SDL_FPoint b)
{
    return a.x * b.x + a.y * b.y;
}

} // namespace

Color mix(Color a, Color b, float t)
{
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
            a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t};
}

Color fade(Color c, float f)
{
    c.a *= f;
    return c;
}

Color shade(Color c, float f)
{
    return {std::min(c.r * f, 1.0f), std::min(c.g * f, 1.0f),
            std::min(c.b * f, 1.0f), c.a};
}

Canvas::Canvas(SDL_Renderer* renderer) : renderer_(renderer) {}

void Canvas::setPixelScale(float pixelsPerUnit)
{
    pixel_ = 1.0f / std::max(pixelsPerUnit, 0.1f);
}

void Canvas::flush()
{
    if (indexCount_ > 0) {
        SDL_SetRenderDrawBlendMode(renderer_, additive_ ? SDL_BLENDMODE_ADD
                                                        : SDL_BLENDMODE_BLEND);
        SDL_RenderGeometry(renderer_, nullptr, vertices_.data(), vertexCount_,
                           indices_.data(), indexCount_);
    }
    vertexCount_ = 0;
    indexCount_ = 0;
}

void Canvas::push()
{
    saved_.push_back(frame_);
}

void Canvas::pop()
{
    if (!saved_.empty()) {
        frame_ = saved_.back();
        saved_.pop_back();
    }
}

void Canvas::translate(float x, float y)
{
    frame_.tx += frame_.a * x + frame_.c * y;
    frame_.ty += frame_.b * x + frame_.d * y;
}

void Canvas::rotate(float radians)
{
    const float cs = std::cos(radians);
    const float sn = std::sin(radians);
    const Frame f = frame_;
    frame_.a = f.a * cs + f.c * sn;
    frame_.b = f.b * cs + f.d * sn;
    frame_.c = f.c * cs - f.a * sn;
    frame_.d = f.d * cs - f.b * sn;
}

void Canvas::scale(float s)
{
    frame_.a *= s;
    frame_.b *= s;
    frame_.c *= s;
    frame_.d *= s;
}

void Canvas::setAdditive(bool additive)
{
    if (additive != additive_) {
        flush();
        additive_ = additive;
    }
}

void Canvas::rect(float x, float y, float w, float h, Color top,
                  Color bottom)
{
    const SDL_FPoint p[4] = {map(x, y), map(x + w, y), map(x + w, y + h),
                             map(x, y + h)};
    const Color c[4] = {top, top, bottom, bottom};
    fill(p, c, 4, nullptr);
}

void Canvas::roundRect(float x, float y, float w, float h, float radius,
                       Color top, Color bottom)
{
    if (w <= 0.0f || h <= 0.0f) {
        return;
    }
    const float r = std::clamp(radius, 0.0f, std::min(w, h) * 0.5f);
    const int perCorner = std::max(2, segmentsFor(r) / 4);
    const float cx[4] = {x + w - r, x + w - r, x + r, x + r};
    const float cy[4] = {y + r, y + h - r, y + h - r, y + r};
    points_.clear();
    colors_.clear();
    for (int corner = 0; corner < 4; ++corner) {
        const float start = (corner - 1) * 0.5f * pi;
        for (int i = 0; i <= perCorner; ++i) {
            const float a = start + 0.5f * pi * i / perCorner;
            const float py = cy[corner] + r * std::sin(a);
            addPoint(cx[corner] + r * std::cos(a), py,
                     mix(top, bottom, (py - y) / h));
        }
    }
    fill(points_.data(), colors_.data(), static_cast<int>(points_.size()),
         nullptr);
}

void Canvas::softRect(float x, float y, float w, float h, float radius,
                      float spread, Color c)
{
    const float r = std::clamp(radius, 0.0f, std::min(w, h) * 0.5f);
    const int perCorner = std::max(2, segmentsFor(r + spread) / 4);
    const float cx[4] = {x + w - r, x + w - r, x + r, x + r};
    const float cy[4] = {y + r, y + h - r, y + h - r, y + r};
    // Three outlines: the shape itself, partway out, and the faded edge.
    const float reach[3] = {0.0f, spread * 0.4f, spread};
    const float strength[3] = {1.0f, 0.36f, 0.0f};
    const int center = vertexAt(map(x + w * 0.5f, y + h * 0.5f), c);
    const int count = 4 * (perCorner + 1);
    for (int ring = 0; ring < 3; ++ring) {
        for (int corner = 0; corner < 4; ++corner) {
            const float start = (corner - 1) * 0.5f * pi;
            for (int i = 0; i <= perCorner; ++i) {
                const float a = start + 0.5f * pi * i / perCorner;
                const float d = r + reach[ring];
                vertexAt(map(cx[corner] + d * std::cos(a),
                             cy[corner] + d * std::sin(a)),
                         fade(c, strength[ring]));
            }
        }
    }
    for (int i = 0; i < count; ++i) {
        const int j = (i + 1) % count;
        addTriangle(center, center + 1 + i, center + 1 + j);
        for (int ring = 0; ring < 2; ++ring) {
            const int in = center + 1 + ring * count;
            const int out = in + count;
            addTriangle(in + i, out + i, out + j);
            addTriangle(in + i, out + j, in + j);
        }
    }
}

void Canvas::ellipse(float cx, float cy, float rx, float ry, Color top,
                     Color bottom)
{
    if (rx <= 0.0f || ry <= 0.0f) {
        return;
    }
    const int n = segmentsFor(std::max(rx, ry));
    points_.clear();
    colors_.clear();
    for (int i = 0; i < n; ++i) {
        const float a = 2.0f * pi * i / n;
        const float py = cy + ry * std::sin(a);
        addPoint(cx + rx * std::cos(a), py,
                 mix(top, bottom, (py - (cy - ry)) / (2.0f * ry)));
    }
    fill(points_.data(), colors_.data(), static_cast<int>(points_.size()),
         nullptr);
}

void Canvas::circle(float cx, float cy, float r, Color c)
{
    ellipse(cx, cy, r, r, c, c);
}

void Canvas::glow(float cx, float cy, float rx, float ry, Color c)
{
    // A glow has no hard edge to show its corners, so it needs few of them.
    constexpr int rings = 5;
    const int n = std::clamp(segmentsFor(std::max(rx, ry)) / 2, 16, 40);
    const int center = vertexAt(map(cx, cy), c);
    for (int ring = 1; ring <= rings; ++ring) {
        const float t = static_cast<float>(ring) / rings;
        const Color ringColor = fade(c, (1.0f - t) * (1.0f - t));
        for (int i = 0; i < n; ++i) {
            const float a = 2.0f * pi * i / n;
            vertexAt(map(cx + rx * t * std::cos(a), cy + ry * t * std::sin(a)),
                     ringColor);
        }
    }
    for (int i = 0; i < n; ++i) {
        const int j = (i + 1) % n;
        addTriangle(center, center + 1 + i, center + 1 + j);
        for (int ring = 1; ring < rings; ++ring) {
            const int in = center + 1 + (ring - 1) * n;
            const int out = in + n;
            addTriangle(in + i, out + i, out + j);
            addTriangle(in + i, out + j, in + j);
        }
    }
}

void Canvas::band(float cx, float cy, float rx0, float ry0, float rx1,
                  float ry1, Color inner, Color outer)
{
    const int n = 64;
    const int first = vertexCount_;
    for (int i = 0; i < n; ++i) {
        const float a = 2.0f * pi * i / n;
        vertexAt(map(cx + rx0 * std::cos(a), cy + ry0 * std::sin(a)), inner);
        vertexAt(map(cx + rx1 * std::cos(a), cy + ry1 * std::sin(a)), outer);
    }
    for (int i = 0; i < n; ++i) {
        const int j = (i + 1) % n;
        addTriangle(first + 2 * i, first + 2 * i + 1, first + 2 * j + 1);
        addTriangle(first + 2 * i, first + 2 * j + 1, first + 2 * j);
    }
}

void Canvas::polygon(const SDL_FPoint* points, int count, Color top,
                     Color bottom)
{
    float lowest = points[0].y;
    float highest = points[0].y;
    for (int i = 1; i < count; ++i) {
        lowest = std::max(lowest, points[i].y);
        highest = std::min(highest, points[i].y);
    }
    const float span = std::max(lowest - highest, 0.001f);
    points_.clear();
    colors_.clear();
    for (int i = 0; i < count; ++i) {
        addPoint(points[i].x, points[i].y,
                 mix(top, bottom, (points[i].y - highest) / span));
    }
    fill(points_.data(), colors_.data(), static_cast<int>(points_.size()),
         nullptr);
}

void Canvas::polygon(const SDL_FPoint* points, int count, Color c)
{
    polygon(points, count, c, c);
}

void Canvas::fan(SDL_FPoint hub, const SDL_FPoint* points, int count,
                 Color c)
{
    points_.clear();
    colors_.clear();
    for (int i = 0; i < count; ++i) {
        addPoint(points[i].x, points[i].y, c);
    }
    const SDL_FPoint mappedHub = map(hub.x, hub.y);
    fill(points_.data(), colors_.data(), static_cast<int>(points_.size()),
         &mappedHub);
}

void Canvas::line(float x0, float y0, float x1, float y1, float width,
                  Color c)
{
    const SDL_FPoint p[2] = {{x0, y0}, {x1, y1}};
    polyline(p, 2, width, c);
}

void Canvas::polyline(const SDL_FPoint* points, int count, float width,
                      Color c)
{
    SDL_FPoint* out = room(count);
    for (int i = 0; i < count; ++i) {
        out[i] = map(points[i].x, points[i].y);
    }
    stroke(out, count, width * frameScale(), c);
}

void Canvas::arc(float cx, float cy, float r, float from, float to,
                 float width, Color c)
{
    const float share = std::fabs(to - from) / (2.0f * pi);
    const int n = std::max(2, static_cast<int>(segmentsFor(r) * share) + 1);
    SDL_FPoint* out = room(n + 1);
    for (int i = 0; i <= n; ++i) {
        const float a = from + (to - from) * i / n;
        out[i] = map(cx + r * std::cos(a), cy + r * std::sin(a));
    }
    stroke(out, n + 1, width * frameScale(), c);
}

void Canvas::text(std::string_view s, float x, float y, float size, Color c,
                  Align align, float weight)
{
    const float u = size / glyphHeight;
    float pen = x;
    if (align != Align::Left) {
        const float w = textWidth(s, size);
        pen -= align == Align::Center ? w * 0.5f : w;
    }
    const float top = y - size * 0.5f;
    const float thickness = size * weight * frameScale();
    for (const char ch : s) {
        const Glyph* glyph = findGlyph(ch);
        if (glyph == nullptr) {
            glyph = findGlyph(' ');
        }
        for (const std::vector<SDL_FPoint>& line : glyph->strokes) {
            const int count = static_cast<int>(line.size());
            const SDL_FPoint* in = line.data();
            SDL_FPoint* out = room(count);
            for (int i = 0; i < count; ++i) {
                out[i] = map(pen + in[i].x * u, top + in[i].y * u);
            }
            stroke(out, count, thickness, c);
        }
        pen += (glyph->width + glyphGap) * u;
    }
}

float Canvas::textWidth(std::string_view s, float size) const
{
    float units = 0.0f;
    for (const char ch : s) {
        const Glyph* glyph = findGlyph(ch);
        units += (glyph != nullptr ? glyph->width : 3.2f) + glyphGap;
    }
    if (!s.empty()) {
        units -= glyphGap;
    }
    return units * size / glyphHeight;
}

std::vector<std::string> Canvas::wrap(std::string_view s, float size,
                                      float maxWidth) const
{
    std::vector<std::string> lines;
    std::string line;
    size_t start = 0;
    while (start <= s.size()) {
        const size_t space = s.find_first_of(" \n", start);
        const size_t end = space == std::string_view::npos ? s.size() : space;
        const std::string word(s.substr(start, end - start));
        const std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && textWidth(longer, size) > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = longer;
        }
        if (end < s.size() && s[end] == '\n') {
            lines.push_back(line);
            line.clear();
        }
        start = end + 1;
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}

int Canvas::addVertex(float x, float y, Color c)
{
    return vertexAt(map(x, y), c);
}

void Canvas::addTriangle(int a, int b, int c)
{
    // The buffers only ever grow, and are written through plain pointers,
    // because vector's checks make push_back slow in Debug builds.
    if (indexCount_ + 3 > static_cast<int>(indices_.size())) {
        indices_.resize(indices_.size() * 2 + 30000);
    }
    int* out = indices_.data() + indexCount_;
    out[0] = a;
    out[1] = b;
    out[2] = c;
    indexCount_ += 3;
}

SDL_FPoint Canvas::map(float x, float y) const
{
    return {frame_.a * x + frame_.c * y + frame_.tx,
            frame_.b * x + frame_.d * y + frame_.ty};
}

float Canvas::frameScale() const
{
    return std::sqrt(std::fabs(frame_.a * frame_.d - frame_.b * frame_.c));
}

int Canvas::segmentsFor(float radius) const
{
    const float pixels = radius * frameScale() / pixel_;
    return std::clamp(static_cast<int>(pixels * 0.7f) + 10, 12, 72);
}

int Canvas::vertexAt(SDL_FPoint p, Color c)
{
    if (vertexCount_ == static_cast<int>(vertices_.size())) {
        vertices_.resize(vertices_.size() * 2 + 10000);
    }
    SDL_Vertex* out = vertices_.data() + vertexCount_;
    out->position = p;
    out->color = c;
    out->tex_coord = {0.0f, 0.0f};
    return vertexCount_++;
}

void Canvas::addPoint(float x, float y, Color c)
{
    const SDL_FPoint p = map(x, y);
    if (!points_.empty() && length(between(points_.back(), p)) < 0.01f) {
        return;
    }
    points_.push_back(p);
    colors_.push_back(c);
}

void Canvas::fill(const SDL_FPoint* p, const Color* colors, int count,
                  const SDL_FPoint* hub)
{
    while (count > 2 && length(between(p[count - 1], p[0])) < 0.01f) {
        --count;
    }
    if (count < 3) {
        return;
    }
    // The sign of the area tells which way round the corners go, and so
    // which side of each edge is outside.
    float area = 0.0f;
    SDL_FPoint middle{0.0f, 0.0f};
    Color middleColor{0.0f, 0.0f, 0.0f, 0.0f};
    for (int i = 0; i < count; ++i) {
        const SDL_FPoint a = p[i];
        const SDL_FPoint b = p[(i + 1) % count];
        area += a.x * b.y - b.x * a.y;
        middle.x += a.x / count;
        middle.y += a.y / count;
        middleColor.r += colors[i].r / count;
        middleColor.g += colors[i].g / count;
        middleColor.b += colors[i].b / count;
        middleColor.a += colors[i].a / count;
    }
    if (hub != nullptr) {
        middle = *hub;
        middleColor = colors[0];
    }
    const float side = area > 0.0f ? 1.0f : -1.0f;
    const float half = pixel_ * 0.5f;
    const int center = vertexAt(middle, middleColor);
    for (int i = 0; i < count; ++i) {
        const SDL_FPoint e0 = unit(between(p[(i + count - 1) % count], p[i]));
        const SDL_FPoint e1 = unit(between(p[i], p[(i + 1) % count]));
        const SDL_FPoint n0{side * e0.y, -side * e0.x};
        const SDL_FPoint n1{side * e1.y, -side * e1.x};
        const SDL_FPoint out = unit({n0.x + n1.x, n0.y + n1.y});
        const float reach = half / std::max(0.35f, dot(out, n0));
        vertexAt({p[i].x - out.x * reach, p[i].y - out.y * reach}, colors[i]);
        vertexAt({p[i].x + out.x * reach, p[i].y + out.y * reach},
                 fade(colors[i], 0.0f));
    }
    for (int i = 0; i < count; ++i) {
        const int j = (i + 1) % count;
        const int inA = center + 1 + 2 * i;
        const int inB = center + 1 + 2 * j;
        addTriangle(center, inA, inB);
        addTriangle(inA, inA + 1, inB + 1);
        addTriangle(inA, inB + 1, inB);
    }
}

void Canvas::stroke(const SDL_FPoint* p, int count, float width, Color c)
{
    if (count <= 0) {
        return;
    }
    if (static_cast<int>(clean_.size()) < count) {
        clean_.resize(static_cast<size_t>(count));
    }
    // Points closer together than about half the line's width can't be
    // seen, so they are dropped, though the line still ends where it should.
    SDL_FPoint* kept = clean_.data();
    const float gap = std::clamp(0.45f * width, 0.01f, 1.5f);
    int n = 0;
    for (int i = 0; i < count; ++i) {
        if (n > 0 && length(between(kept[n - 1], p[i])) < gap) {
            if (i == count - 1 && n > 1) {
                kept[n - 1] = p[i];
            }
            continue;
        }
        kept[n++] = p[i];
    }
    // Lines thinner than a pixel get fainter instead of thinner.
    if (width < pixel_) {
        c.a *= width / pixel_;
        width = pixel_;
    }
    const float core = (width - pixel_) * 0.5f;
    const float outer = (width + pixel_) * 0.5f;
    if (n == 1) {
        cap(kept[0], {1.0f, 0.0f}, core * 1.15f, outer * 1.15f, c, true);
        return;
    }
    // Sharp corners split the line and get a round dot of their own.
    corners_.clear();
    for (int i = 1; i + 1 < n; ++i) {
        const SDL_FPoint d0 = unit(between(kept[i - 1], kept[i]));
        const SDL_FPoint d1 = unit(between(kept[i], kept[i + 1]));
        if (dot(d0, d1) < 0.6f) {
            corners_.push_back(i);
        }
    }
    const bool closes = n > 3 && length(between(kept[0], kept[n - 1])) < 0.05f;
    if (closes && corners_.empty()) {
        const SDL_FPoint d0 = unit(between(kept[n - 2], kept[0]));
        const SDL_FPoint d1 = unit(between(kept[0], kept[1]));
        if (dot(d0, d1) >= 0.6f) {
            strokeRun(kept, n - 1, core, outer, c, true, false, false);
            return;
        }
    }
    int start = 0;
    for (const int corner : corners_) {
        strokeRun(kept + start, corner - start + 1, core, outer, c, false,
                  start == 0, false);
        cap(kept[corner], {1.0f, 0.0f}, core, outer, c, true);
        start = corner;
    }
    strokeRun(kept + start, n - start, core, outer, c, false, start == 0,
              true);
}

SDL_FPoint* Canvas::room(int count)
{
    if (static_cast<int>(mapped_.size()) < count) {
        mapped_.resize(static_cast<size_t>(count));
    }
    return mapped_.data();
}

void Canvas::strokeRun(const SDL_FPoint* p, int count, float core,
                       float outer, Color c, bool loop, bool capStart,
                       bool capEnd)
{
    const int first = vertexCount_;
    const Color clear = fade(c, 0.0f);
    for (int i = 0; i < count; ++i) {
        const bool hasBefore = loop || i > 0;
        const bool hasAfter = loop || i + 1 < count;
        const SDL_FPoint before = p[(i + count - 1) % count];
        const SDL_FPoint after = p[(i + 1) % count];
        const SDL_FPoint in =
            hasBefore ? unit(between(before, p[i])) : SDL_FPoint{0, 0};
        const SDL_FPoint out =
            hasAfter ? unit(between(p[i], after)) : SDL_FPoint{0, 0};
        SDL_FPoint along = unit({in.x + out.x, in.y + out.y});
        if (length(along) < 0.5f) {
            along = hasAfter ? out : in;
        }
        const SDL_FPoint normal{-along.y, along.x};
        float miter = 1.0f;
        if (hasBefore && hasAfter) {
            miter = 1.0f / std::max(0.4f, dot(normal, {-out.y, out.x}));
        }
        const float wide = outer * miter;
        const float narrow = core * miter;
        vertexAt({p[i].x + normal.x * wide, p[i].y + normal.y * wide}, clear);
        vertexAt({p[i].x + normal.x * narrow, p[i].y + normal.y * narrow}, c);
        vertexAt({p[i].x - normal.x * narrow, p[i].y - normal.y * narrow}, c);
        vertexAt({p[i].x - normal.x * wide, p[i].y - normal.y * wide}, clear);
    }
    const int segments = loop ? count : count - 1;
    for (int i = 0; i < segments; ++i) {
        const int a = first + 4 * i;
        const int b = first + 4 * ((i + 1) % count);
        for (int strip = 0; strip < 3; ++strip) {
            addTriangle(a + strip, a + strip + 1, b + strip);
            addTriangle(a + strip + 1, b + strip + 1, b + strip);
        }
    }
    if (!loop && capStart) {
        cap(p[0], unit(between(p[1], p[0])), core, outer, c, false);
    }
    if (!loop && capEnd) {
        cap(p[count - 1], unit(between(p[count - 2], p[count - 1])), core,
            outer, c, false);
    }
}

void Canvas::cap(SDL_FPoint at, SDL_FPoint dir, float core, float outer,
                 Color c, bool full)
{
    const float start = full ? 0.0f : std::atan2(dir.y, dir.x) - 0.5f * pi;
    const float sweep = full ? 2.0f * pi : pi;
    const float pixels = outer / pixel_;
    const int wanted = static_cast<int>(pixels * (full ? 2.5f : 1.3f)) + 4;
    const int n = std::clamp(wanted, full ? 8 : 4, 48);
    const int center = vertexAt(at, c);
    for (int i = 0; i <= n; ++i) {
        const float a = start + sweep * i / n;
        const SDL_FPoint d{std::cos(a), std::sin(a)};
        vertexAt({at.x + d.x * core, at.y + d.y * core}, c);
        vertexAt({at.x + d.x * outer, at.y + d.y * outer}, fade(c, 0.0f));
    }
    for (int i = 0; i < n; ++i) {
        const int in0 = center + 1 + 2 * i;
        const int in1 = in0 + 2;
        addTriangle(center, in0, in1);
        addTriangle(in0, in0 + 1, in1 + 1);
        addTriangle(in0, in1 + 1, in1);
    }
}
