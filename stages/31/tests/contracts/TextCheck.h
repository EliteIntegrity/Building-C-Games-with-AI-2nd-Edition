// The checks that a canvas measures and wraps text by Canvas.h's rules,
// from Chapter 15, which hold whatever its font.
#pragma once
#include <string>    // std::string, for the text
#include <vector>    // std::vector, for spans
#include "screen/draw/Canvas.h"

// From Chapter 15: the checks that a canvas measures and wraps text by the
// rules in Canvas.h that hold whatever its font. They measure only with the
// canvas's own lineWidth() and lineHeight(), so they can check any canvas,
// the real one as well as the recording one, which Chapter 15's tests check
// with them, the wrapping at every width. Each fails the test once for each
// rule that's broken, and makes no assertion of what's right, so that
// thousands of them stay quick, as PartCheck.h's do. A test says which text
// and width it checked with CAPTURE(), so a failure says too

namespace screen::draw
{

// Checks how the canvas measures this text, at every size and in either
// weight, against the rules in Canvas.h: no text is 0 wide; the text is
// never narrower for another character, or at a bigger size; a line of
// spans cut from it, in both weights, is as wide as its spans together; and
// a line is taller at each bigger size
void checkMeasuring(const Canvas& canvas, const std::string& text);

// Checks the lines that the canvas wraps the text into, at this width, size
// and weight, against every rule in Canvas.h: they're the text's own
// characters, in order, with nothing between them but the spaces and
// newlines where they end; none starts or ends with a space, holds a
// newline, or splits a character; none is wider than the width but a line
// of one character; each that ends at a space ends there because the next
// word wouldn't fit, or is too wide for a line of its own; each that ends
// in a word is all of that word that would fit, and holds no other word;
// and an empty line comes only between two newlines with no word between
// them, never first or last, so text with no words takes no lines
void checkWrapping(const Canvas& canvas, const std::string& text, int width,
                   TextSize size, Weight weight);

// Checks the lines that the canvas wraps the spans into, at this width and
// size, against every rule in Canvas.h: their text, line by line, by
// checkWrapping()'s rules for the spans' text together, measuring each
// span's part in its own weight; and each line, its pieces of the spans
// that fall on it, in order, one of each, with each span's color and
// weight, with no empty piece, so an empty line has no spans
void checkSpanWrapping(const Canvas& canvas, const std::vector<Span>& spans,
                       int width, TextSize size);

}
