// How the recording canvas records each call made to draw on it, and finds
// what was drawn where, as RecordingCanvas.h says. How it measures and
// wraps text is in RecordingWrap.cpp, and how it writes a call as text in
// CallText.cpp
#include "RecordingCanvas.h"
#include <algorithm>  // std::find_if, for the pictures a canvas has
#include <string>     // std::string, for text
#include <utility>    // std::move, for calls and pictures
#include <vector>     // std::vector, for calls

namespace screen::draw
{

namespace
{

// Whether a call has a box: a FillBox, an OutlineBox, a Text, a Spans, a
// Picture, and from Chapter 29 a RoundedBox or a Glow
bool hasBox(const Call& call)
{
    return call.kind != CallKind::Line && call.kind != CallKind::Light;
}

// Whether a call drew text: a Text or a Spans
bool drewText(const Call& call)
{
    return call.kind == CallKind::Text || call.kind == CallKind::Spans;
}

// The box a call drew over: a Picture's, the box it was drawn in, and
// every other's, the box it was given
const Box& boxOf(const Call& call)
{
    return call.kind == CallKind::Picture ? call.drawn : call.box;
}

// Whether a box is inside an area, on its edges included
bool isInside(const Box& box, const Box& area)
{
    return box.x >= area.x && box.y >= area.y &&
           box.x + box.width <= area.x + area.width &&
           box.y + box.height <= area.y + area.height;
}

// Whether a point is inside an area, on its edges included
bool isInside(Point point, const Box& area)
{
    return point.x >= area.x && point.y >= area.y &&
           point.x <= area.x + area.width && point.y <= area.y + area.height;
}

}

RecordingCanvas::RecordingCanvas(std::vector<std::string> pictures)
{
    for (std::string& name : pictures)
    {
        pictures_.push_back({std::move(name), 0, 0});
    }
}

void RecordingCanvas::addPicture(const std::string& name, int width,
                                 int height)
{
    const auto found =
        std::find_if(pictures_.begin(), pictures_.end(),
                     [&name](const Shape& shape)
                     {
                         return shape.name == name;
                     });
    if (found != pictures_.end())
    {
        found->width = width;
        found->height = height;
        return;
    }
    pictures_.push_back({name, width, height});
}

void RecordingCanvas::fillBox(const Box& box, Color color)
{
    Call call;
    call.kind = CallKind::FillBox;
    call.box = box;
    call.color = color;
    record(std::move(call));
}

void RecordingCanvas::outlineBox(const Box& box, Color color, int thickness)
{
    Call call;
    call.kind = CallKind::OutlineBox;
    call.box = box;
    call.color = color;
    call.thickness = thickness;
    record(std::move(call));
}

void RecordingCanvas::drawLine(Point from, Point to, Color color,
                               int thickness)
{
    Call call;
    call.kind = CallKind::Line;
    call.from = from;
    call.to = to;
    call.color = color;
    call.thickness = thickness;
    record(std::move(call));
}

void RecordingCanvas::drawText(const std::string& text, const Box& box,
                               TextSize size, Align align, Color color,
                               Weight weight)
{
    Call call;
    call.kind = CallKind::Text;
    call.text = text;
    call.box = box;
    call.size = size;
    call.align = align;
    call.color = color;
    call.weight = weight;
    record(std::move(call));
}

void RecordingCanvas::drawSpans(const std::vector<Span>& spans,
                                const Box& box, TextSize size, Align align)
{
    Call call;
    call.kind = CallKind::Spans;
    call.spans = spans;
    call.text = textOf(spans);
    call.box = box;
    call.size = size;
    call.align = align;
    record(std::move(call));
}

void RecordingCanvas::drawPicture(const std::string& name, const Box& box)
{
    drawPicture(name, box, Color{255, 255, 255, 255});
}

void RecordingCanvas::drawPicture(const std::string& name, const Box& box,
                                  Color tint)
{
    Call call;
    call.kind = CallKind::Picture;
    call.text = name;
    call.box = box;
    call.drawn = box;
    call.tint = tint;
    const auto found =
        std::find_if(pictures_.begin(), pictures_.end(),
                     [&name](const Shape& shape)
                     {
                         return shape.name == name;
                     });
    call.missing = found == pictures_.end();
    if (!call.missing && (found->width > 0 || found->height > 0))
    {
        call.drawn = fittedBox(found->width, found->height, box);
    }
    record(std::move(call));
}

void RecordingCanvas::drawRoundedBox(const Box& box, int radius, Color fill,
                                     Color edge, int thickness)
{
    Call call;
    call.kind = CallKind::RoundedBox;
    call.box = box;
    call.radius = radius;
    call.color = fill;
    call.edge = edge;
    call.thickness = thickness;
    record(std::move(call));
}

void RecordingCanvas::drawGlow(Point middle, int radius, Color color)
{
    Call call;
    call.kind = CallKind::Glow;
    call.middle = middle;
    call.radius = radius;
    call.color = color;
    call.box = {middle.x - radius + 1, middle.y - radius + 1, 2 * radius - 1,
                2 * radius - 1};
    record(std::move(call));
}

void RecordingCanvas::addGlow(Point middle, int radius, Color color)
{
    drawGlow(middle, radius, color);
    calls_.back().adds = true;
}

void RecordingCanvas::lightScreen(int light)
{
    Call call;
    call.kind = CallKind::Light;
    call.light = light;
    record(std::move(call));
}

const std::vector<Call>& RecordingCanvas::calls() const
{
    return calls_;
}

void RecordingCanvas::clear()
{
    calls_.clear();
}

std::vector<Call> RecordingCanvas::callsOf(CallKind kind) const
{
    std::vector<Call> found;
    for (const Call& call : calls_)
    {
        if (call.kind == kind)
        {
            found.push_back(call);
        }
    }
    return found;
}

std::vector<Call> RecordingCanvas::callsWithText(
    const std::string& text) const
{
    std::vector<Call> found;
    for (const Call& call : calls_)
    {
        if (drewText(call) && call.text == text)
        {
            found.push_back(call);
        }
    }
    return found;
}

std::vector<Call> RecordingCanvas::callsOfPicture(
    const std::string& name) const
{
    std::vector<Call> found;
    for (const Call& call : calls_)
    {
        if (call.kind == CallKind::Picture && call.text == name)
        {
            found.push_back(call);
        }
    }
    return found;
}

std::vector<Call> RecordingCanvas::callsAt(Point point) const
{
    std::vector<Call> found;
    for (const Call& call : calls_)
    {
        if (hasBox(call) && boxOf(call).contains(point))
        {
            found.push_back(call);
        }
    }
    return found;
}

std::vector<Call> RecordingCanvas::callsInside(const Box& area) const
{
    std::vector<Call> found;
    for (const Call& call : calls_)
    {
        const bool inside =
            call.kind == CallKind::Line
                ? isInside(call.from, area) && isInside(call.to, area)
                : hasBox(call) && isInside(boxOf(call), area);
        if (inside)
        {
            found.push_back(call);
        }
    }
    return found;
}

std::vector<std::string> RecordingCanvas::texts() const
{
    std::vector<std::string> found;
    for (const Call& call : calls_)
    {
        if (drewText(call))
        {
            found.push_back(call.text);
        }
    }
    return found;
}

std::vector<std::string> RecordingCanvas::textsInside(const Box& area) const
{
    std::vector<std::string> found;
    for (const Call& call : callsInside(area))
    {
        if (drewText(call))
        {
            found.push_back(call.text);
        }
    }
    return found;
}

void RecordingCanvas::record(Call call)
{
    call.place = calls_.size();
    calls_.push_back(std::move(call));
}

std::string textOf(const std::vector<Span>& spans)
{
    std::string text;
    for (const Span& span : spans)
    {
        text += span.text;
    }
    return text;
}

std::string linesText(const std::vector<std::string>& lines)
{
    std::string text;
    for (const std::string& line : lines)
    {
        text += (text.empty() ? "[" : " [") + line + "]";
    }
    return text;
}

}
