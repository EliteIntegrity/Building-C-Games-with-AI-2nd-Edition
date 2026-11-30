// The checks that a canvas measures and wraps text by the rules in Canvas.h,
// from Chapter 15, as TextCheck.h says. The wrapping checks follow the lines
// through the text they came from, and every check measures only with the
// canvas's own lineWidth() and lineHeight(), so each rule is checked
// whatever the canvas's font. Each gathers what's wrong and reports only
// that, rather than making an assertion of each thing that's right, and
// writes out what's wrong only when something is, so they stay quick
#include "TextCheck.h"
#include <algorithm>   // std::count, for the newlines between two lines
#include <cstddef>     // std::size_t, for places in the text
#include <functional>  // std::function, for how a piece of text is measured
#include <iterator>    // std::size, for how many text sizes there are
#include <string>      // std::string and std::to_string, for problems
#include "doctest/doctest.h"
#include "RecordingCanvas.h"

namespace screen::draw
{

namespace
{

// What's wrong with what a canvas measured or wrapped, a sentence each
using Problems = std::vector<std::string>;

// How wide the text from one place to another is, the second place not
// included, as the canvas measures it on a line
using Measure = std::function<int(std::size_t from, std::size_t to)>;

// What spaces and newlines are, to find what isn't one
constexpr const char* BLANKS = " \n";

// The text sizes, from the smallest, and the weights
constexpr TextSize SIZES[] = {TextSize::Tiny, TextSize::Small,
                              TextSize::Medium, TextSize::Large,
                              TextSize::Huge};
constexpr Weight WEIGHTS[] = {Weight::Light, Weight::SemiBold};

// Adds this problem to the others, unless what's needed holds
void need(Problems& problems, bool holds, const std::string& problem)
{
    if (!holds)
    {
        problems.push_back(problem);
    }
}

// Adds a problem with a piece of text to the others, unless what's needed
// holds: the piece in square brackets, and then what's wrong with it
void need(Problems& problems, bool holds, const std::string& piece,
          const char* problem)
{
    if (!holds)
    {
        problems.push_back("[" + piece + "] " + problem);
    }
}

// Fails the test once for each problem, after what it's about
void report(const Problems& problems, const std::string& about)
{
    for (const std::string& problem : problems)
    {
        FAIL_CHECK(about, ": ", problem);
    }
}

// Whether a byte carries on a UTF-8 character, rather than starting one
bool carriesOn(char byte)
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= 0x80 && value <= 0xBF;
}

// Whether this place in the text is between two characters, or at an end
bool isBetweenCharacters(const std::string& text, std::size_t at)
{
    return at >= text.size() || !carriesOn(text[at]);
}

// Where the character that starts at this place in the text ends
std::size_t characterEnd(const std::string& text, std::size_t at)
{
    std::size_t end = at + 1;
    while (end < text.size() && carriesOn(text[end]))
    {
        ++end;
    }
    return end;
}

// Whether the text is one character
bool isOneCharacter(const std::string& text)
{
    return !text.empty() && characterEnd(text, 0) == text.size();
}

// Which size a problem is at, as in "at size 20"
std::string sizeText(TextSize size)
{
    return "at size " + std::to_string(fontSize(size));
}

// Which weight a problem is in, as in " in Light"
const char* weightText(Weight weight)
{
    return weight == Weight::SemiBold ? " in SemiBold" : " in Light";
}

// Checks the lines, each as text, that the text was wrapped into, at this
// width, against wrapText()'s rules, measuring with the measure. It gives
// back where each line starts in the text, and the text's size for an
// empty line, or for a line not found where it should be
std::vector<std::size_t> checkLines(const std::string& text,
                                    const std::vector<std::string>& lines,
                                    int width, const Measure& measure)
{
    std::vector<std::size_t> starts(lines.size(), text.size());
    Problems problems;
    if (text.find_first_not_of(BLANKS) == std::string::npos)
    {
        need(problems, lines.empty(), "text with no words takes lines");
    }
    else
    {
        need(problems, !lines.empty(), "text with words takes no lines");
        need(problems,
             lines.empty() ||
                 (!lines.front().empty() && !lines.back().empty()),
             "they start or end with an empty line");
    }

    // Where the text after the last line with text in it starts, that
    // line's place, and how many empty lines have come since
    std::size_t after = 0;
    std::size_t previous = lines.size();
    std::size_t empties = 0;
    for (std::size_t place = 0; place < lines.size(); ++place)
    {
        const std::string& line = lines[place];
        need(problems, line.find('\n') == std::string::npos, line,
             "holds a newline");
        if (line.empty())
        {
            ++empties;
            continue;
        }
        need(problems, line.front() != ' ' && line.back() != ' ', line,
             "starts or ends with a space");

        // It's the text's next, after nothing but spaces and newlines
        const std::size_t start = text.find_first_not_of(BLANKS, after);
        if (start == std::string::npos ||
            text.compare(start, line.size(), line) != 0)
        {
            need(problems, false, line,
                 "isn't the text that comes next, after only spaces and "
                 "newlines");
            break;
        }
        starts[place] = start;
        const std::size_t end = start + line.size();
        need(problems, isBetweenCharacters(text, end), line,
             "ends in the middle of a character");
        need(problems, measure(start, end) <= width || isOneCharacter(line),
             line, "is wider than the width, and isn't one character");

        if (previous < lines.size())
        {
            // Two newlines with no word between them leave an empty line
            const auto newlines = static_cast<std::size_t>(
                std::count(text.begin() + static_cast<std::ptrdiff_t>(after),
                           text.begin() + static_cast<std::ptrdiff_t>(start),
                           '\n'));
            need(problems, empties == (newlines > 0 ? newlines - 1 : 0),
                 line, "has the wrong number of empty lines before it, for "
                       "the newlines in the text");

            // A line that ends in a word holds only that word, and as much
            // of it as fits
            const std::string& before = lines[previous];
            const std::size_t from = starts[previous];
            if (after == start)
            {
                need(problems, before.find(' ') == std::string::npos, before,
                     "ends in a word, but holds another");
                need(problems,
                     measure(from, characterEnd(text, start)) > width,
                     before, "ends in a word before it had to");
            }

            // A line that ends at a space ends there because the next word
            // wouldn't fit on it, or is too wide for a line of its own
            if (after < start && newlines == 0)
            {
                std::size_t word = text.find_first_of(BLANKS, start);
                word = word == std::string::npos ? text.size() : word;
                need(problems,
                     measure(from, word) > width ||
                         measure(start, word) > width,
                     before, "ends before a word that would fit on it");
            }
        }
        previous = place;
        empties = 0;
        after = end;
    }
    need(problems,
         lines.empty() ||
             text.find_first_not_of(BLANKS, after) == std::string::npos,
         "they leave out some of the text's end");
    if (!problems.empty())
    {
        report(problems, "the lines " + linesText(lines));
    }
    return starts;
}

// The pieces of the spans that the text from one place to another in their
// text together falls in, the second place not included: one for each span
// it touches, with that span's color and weight, and none that's empty
std::vector<Span> piecesOf(const std::vector<Span>& spans, std::size_t from,
                           std::size_t to)
{
    std::vector<Span> pieces;
    std::size_t start = 0;
    for (const Span& span : spans)
    {
        const std::size_t end = start + span.text.size();
        const std::size_t first = from > start ? from : start;
        const std::size_t last = to < end ? to : end;
        if (first < last)
        {
            pieces.push_back(Span{span.text.substr(first - start,
                                                   last - first),
                                  span.color, span.weight});
        }
        start = end;
    }
    return pieces;
}

}

void checkMeasuring(const Canvas& canvas, const std::string& text)
{
    Problems problems;
    for (const TextSize size : SIZES)
    {
        for (const Weight weight : WEIGHTS)
        {
            if (canvas.lineWidth("", size, weight) != 0)
            {
                problems.push_back("no text isn't 0 wide " +
                                   sizeText(size) + weightText(weight));
            }

            // Each character more leaves it no narrower
            int before = 0;
            for (std::size_t end = 0; end < text.size();)
            {
                end = characterEnd(text, end);
                const std::string start = text.substr(0, end);
                const int width = canvas.lineWidth(start, size, weight);
                if (width < before)
                {
                    problems.push_back("[" + start + "] is narrower than it "
                                       "is without its last character, " +
                                       sizeText(size) + weightText(weight));
                }
                before = width;
            }
        }

        // A line of spans cut from it, three characters each, in turn Light
        // and SemiBold, is as wide as its spans together
        std::vector<Span> spans;
        int together = 0;
        for (std::size_t start = 0; start < text.size();)
        {
            std::size_t end = start;
            for (int count = 0; count < 3 && end < text.size(); ++count)
            {
                end = characterEnd(text, end);
            }
            const Weight weight =
                spans.size() % 2 == 0 ? Weight::Light : Weight::SemiBold;
            spans.push_back(
                Span{text.substr(start, end - start), Color{}, weight});
            together += canvas.lineWidth(spans.back().text, size, weight);
            start = end;
        }
        if (canvas.lineWidth(spans, size) != together)
        {
            problems.push_back("a line of spans cut from it isn't as wide as "
                               "its spans together, " + sizeText(size));
        }
    }

    // At each bigger size, a line is taller, and the text no narrower
    for (std::size_t place = 1; place < std::size(SIZES); ++place)
    {
        const TextSize smaller = SIZES[place - 1];
        const TextSize bigger = SIZES[place];
        if (canvas.lineHeight(bigger) <= canvas.lineHeight(smaller))
        {
            problems.push_back("a line isn't taller " + sizeText(bigger) +
                               " than " + sizeText(smaller));
        }
        for (const Weight weight : WEIGHTS)
        {
            if (canvas.lineWidth(text, bigger, weight) <
                canvas.lineWidth(text, smaller, weight))
            {
                problems.push_back("it's narrower " + sizeText(bigger) +
                                   " than " + sizeText(smaller) +
                                   weightText(weight));
            }
        }
    }
    report(problems, "measuring [" + text + "]");
}

void checkWrapping(const Canvas& canvas, const std::string& text, int width,
                   TextSize size, Weight weight)
{
    const Measure measure = [&](std::size_t from, std::size_t to)
    {
        return canvas.lineWidth(text.substr(from, to - from), size, weight);
    };
    checkLines(text, canvas.wrapText(text, width, size, weight), width,
               measure);
}

void checkSpanWrapping(const Canvas& canvas, const std::vector<Span>& spans,
                       int width, TextSize size)
{
    const std::string text = textOf(spans);
    const std::vector<std::vector<Span>> lines =
        canvas.wrapSpans(spans, width, size);
    std::vector<std::string> texts;
    for (const std::vector<Span>& line : lines)
    {
        texts.push_back(textOf(line));
    }

    const Measure measure = [&](std::size_t from, std::size_t to)
    {
        return canvas.lineWidth(piecesOf(spans, from, to), size);
    };
    const std::vector<std::size_t> starts =
        checkLines(text, texts, width, measure);

    // Each line is its pieces of the spans, and an empty line has none
    Problems problems;
    for (std::size_t place = 0; place < lines.size(); ++place)
    {
        if (texts[place].empty())
        {
            need(problems, lines[place].empty(),
                 "an empty line holds empty spans");
        }
        else if (starts[place] < text.size())
        {
            const std::size_t end = starts[place] + texts[place].size();
            need(problems,
                 lines[place] == piecesOf(spans, starts[place], end),
                 texts[place], "isn't its pieces of the spans, one of each, "
                               "in their colors and weights");
        }
    }
    if (!problems.empty())
    {
        report(problems, "the lines " + linesText(texts));
    }
}

}
