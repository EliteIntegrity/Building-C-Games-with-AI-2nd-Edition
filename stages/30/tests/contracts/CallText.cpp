// The recording canvas's calls, and what they're given, as short text, for
// callText() and the StringMakers in RecordingCanvas.h, so a failed check of
// what a screen drew is easy to read
#include <cstdint>   // std::uint8_t, for the parts of a color
#include <string>    // std::string, for the text
#include <vector>    // std::vector, for spans and lines
#include "RecordingCanvas.h"

namespace screen::draw
{

namespace
{

// A kind of call's name, as in FillBox
const char* kindName(CallKind kind)
{
    switch (kind)
    {
    case CallKind::FillBox:
        return "FillBox";
    case CallKind::OutlineBox:
        return "OutlineBox";
    case CallKind::Line:
        return "Line";
    case CallKind::Text:
        return "Text";
    case CallKind::Spans:
        return "Spans";
    case CallKind::Picture:
        return "Picture";
    case CallKind::Light:
        return "Light";
    case CallKind::RoundedBox:
        return "RoundedBox";
    case CallKind::Glow:
        return "Glow";
    }
    return "?";
}

// A text size's name, as in small
const char* sizeName(TextSize size)
{
    switch (size)
    {
    case TextSize::Tiny:
        return "tiny";
    case TextSize::Small:
        return "small";
    case TextSize::Medium:
        return "medium";
    case TextSize::Large:
        return "large";
    case TextSize::Huge:
        return "huge";
    }
    return "?";
}

// An Align's name, as in center
const char* alignName(Align align)
{
    switch (align)
    {
    case Align::Left:
        return "left";
    case Align::Center:
        return "center";
    case Align::Right:
        return "right";
    }
    return "?";
}

// A weight's name, as in semibold
const char* weightName(Weight weight)
{
    return weight == Weight::SemiBold ? "semibold" : "light";
}

// A color as text: its red, green, blue and alpha, in hexadecimal
std::string colorText(const Color& color)
{
    const char* digits = "0123456789abcdef";
    std::string text;
    for (const std::uint8_t part : {color.r, color.g, color.b, color.a})
    {
        text += digits[part / 16];
        text += digits[part % 16];
    }
    return text;
}

// A point as text, as in {16, 24}
std::string pointText(const Point& point)
{
    return "{" + std::to_string(point.x) + ", " + std::to_string(point.y) +
           "}";
}

// A box as text, as in {16, 24, 200, 40}
std::string boxText(const Box& box)
{
    return "{" + std::to_string(box.x) + ", " + std::to_string(box.y) +
           ", " + std::to_string(box.width) + ", " +
           std::to_string(box.height) + "}";
}

// A span as text, as in {"Might 2" e6dcc8ff semibold}
std::string spanText(const Span& span)
{
    return "{\"" + span.text + "\" " + colorText(span.color) + " " +
           weightName(span.weight) + "}";
}

// A line of spans as text, its spans in square brackets
std::string spansText(const std::vector<Span>& spans)
{
    std::string text = "[";
    for (const Span& span : spans)
    {
        text += (text.size() > 1 ? ", " : "") + spanText(span);
    }
    return text + "]";
}

}

std::string callText(const Call& call)
{
    std::string text =
        "#" + std::to_string(call.place) + " " + kindName(call.kind);
    switch (call.kind)
    {
    case CallKind::FillBox:
        return text + " " + boxText(call.box) + " " + colorText(call.color);
    case CallKind::OutlineBox:
        return text + " " + boxText(call.box) + " " + colorText(call.color) +
               " " + std::to_string(call.thickness) + " thick";
    case CallKind::Line:
        return text + " " + pointText(call.from) + " to " +
               pointText(call.to) + " " + colorText(call.color) + " " +
               std::to_string(call.thickness) + " thick";
    case CallKind::Text:
        return text + " \"" + call.text + "\" in " + boxText(call.box) + " " +
               sizeName(call.size) + " " + alignName(call.align) + " " +
               colorText(call.color) + " " + weightName(call.weight);
    case CallKind::Spans:
        return text + " " + spansText(call.spans) + " in " +
               boxText(call.box) + " " + sizeName(call.size) + " " +
               alignName(call.align);
    case CallKind::Picture:
        return text + " " + call.text + " in " + boxText(call.box) +
               (call.drawn == call.box ? ""
                                       : " drawn in " + boxText(call.drawn)) +
               (call.missing ? ", missing" : "") +
               (call.tint == Color{255, 255, 255, 255}
                    ? ""
                    : ", tint " + colorText(call.tint));
    case CallKind::Light:
        return text + " " + std::to_string(call.light);
    case CallKind::RoundedBox:
        return text + " " + boxText(call.box) + " radius " +
               std::to_string(call.radius) + " " + colorText(call.color) +
               " edge " + colorText(call.edge) + " " +
               std::to_string(call.thickness) + " thick";
    case CallKind::Glow:
        return text + " " + pointText(call.middle) + " radius " +
               std::to_string(call.radius) + " " + colorText(call.color);
    }
    return text;
}

}

namespace doctest
{

// The helpers above are in screen::draw, but its types are named in full,
// since doctest has a Color of its own
using namespace screen::draw;

String StringMaker<screen::draw::Color>::convert(
    const screen::draw::Color& color)
{
    return colorText(color).c_str();
}

String StringMaker<screen::draw::Point>::convert(
    const screen::draw::Point& point)
{
    return pointText(point).c_str();
}

String StringMaker<screen::draw::Box>::convert(const screen::draw::Box& box)
{
    return boxText(box).c_str();
}

String StringMaker<screen::draw::Span>::convert(
    const screen::draw::Span& span)
{
    return spanText(span).c_str();
}

String StringMaker<std::vector<screen::draw::Span>>::convert(
    const std::vector<screen::draw::Span>& spans)
{
    return spansText(spans).c_str();
}

String StringMaker<std::vector<std::vector<screen::draw::Span>>>::convert(
    const std::vector<std::vector<screen::draw::Span>>& lines)
{
    std::string text;
    for (const std::vector<screen::draw::Span>& line : lines)
    {
        text += (text.empty() ? "" : " ") + spansText(line);
    }
    return text.c_str();
}

String StringMaker<screen::draw::Call>::convert(
    const screen::draw::Call& call)
{
    return callText(call).c_str();
}

}