// Wrapping text and spans to a width, by the rules Canvas.h gives, with
// the widths of the canvas that's wrapping.
#pragma once
#include <functional>  // std::function, for how a piece of text is measured
#include <string>      // std::string, for the pieces of text measured
#include <vector>      // std::vector, for spans and lines
#include "Canvas.h"

namespace screen::draw
{

// How wide a piece of text is, in this weight, at the size being wrapped, as
// the canvas that's wrapping measures it with lineWidth()
using PieceWidth = std::function<int(const std::string& text, Weight weight)>;

// The lines that the spans take when they're wrapped to this width, by the
// rules that Canvas.h gives for wrapText() and wrapSpans(), so a canvas
// wraps with nothing of its own but its widths. A line, or a run of
// characters that might be one, is as wide as its pieces of the spans
// together, each piece measured whole, in its span's weight, with
// pieceWidth(), just as lineWidth() measures a line of spans
std::vector<std::vector<Span>> wrapWithWidths(const std::vector<Span>& spans,
                                              int width,
                                              const PieceWidth& pieceWidth);

}
