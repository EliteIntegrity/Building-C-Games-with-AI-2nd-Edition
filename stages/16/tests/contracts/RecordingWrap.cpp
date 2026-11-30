// How the recording canvas measures text, by its own rules, and wraps it,
// by the rules in Canvas.h, as RecordingCanvas.h says. Wrapping works on
// the spans' characters, each with the span it's from. By the recording
// canvas's rules a line is as wide as its characters together, so it
// measures any run of them from their widths added up as it goes, and
// tries each line without copying it
#include <cstddef>    // std::size_t and std::ptrdiff_t, for places in lists
#include <string>     // std::string, for text
#include <vector>     // std::vector, for characters, spans and lines
#include "RecordingCanvas.h"

namespace screen::draw
{

namespace
{

// A character of text being wrapped: its bytes, which are one whole UTF-8
// character, and the place of the span it's from
struct Character
{
    std::string bytes;
    std::size_t span = 0;
};

// A line, as the places of its first character and of the character after
// its last, among the characters being wrapped. An empty line has none
struct Run
{
    std::size_t begin = 0;
    std::size_t end = 0;
};

// How wide a character is at this size: 3/5 of the font's size
int characterWidth(TextSize size)
{
    return fontSize(size) * 3 / 5;
}

// Whether a byte carries on a UTF-8 character, rather than starting one
bool carriesOn(char byte)
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= 0x80 && value <= 0xBF;
}

// How many characters the text has: one for each byte that starts one, and
// one more if it starts with a byte that carries one on, with nothing to
// carry on, as charactersOf() splits them
std::size_t characterCount(const std::string& text)
{
    std::size_t count = !text.empty() && carriesOn(text[0]) ? 1 : 0;
    for (const char byte : text)
    {
        count += carriesOn(byte) ? 0 : 1;
    }
    return count;
}

// The spans' characters, one after another, each with its span's place
std::vector<Character> charactersOf(const std::vector<Span>& spans)
{
    std::vector<Character> characters;
    for (std::size_t place = 0; place < spans.size(); ++place)
    {
        bool first = true;
        for (const char byte : spans[place].text)
        {
            if (carriesOn(byte) && !first)
            {
                characters.back().bytes += byte;
            }
            else
            {
                characters.push_back(Character{std::string(1, byte), place});
            }
            first = false;
        }
    }
    return characters;
}

// The lines that the characters take at this width, by the rules in
// Canvas.h, measured with the widths of the characters before each place,
// added up, so the characters from one place to another are as wide as
// the difference between their two places' widths
class Wrapping
{
public:
    // Wraps these characters, with these widths added up, to this width
    Wrapping(const std::vector<Character>& characters,
             const std::vector<int>& before, int width)
        : characters_(characters), before_(before), width_(width)
    {
    }

    // The lines: each newline ends a paragraph, and the lines never start
    // or end with an empty one
    std::vector<Run> lines()
    {
        std::size_t start = 0;
        for (std::size_t at = 0; at <= characters_.size(); ++at)
        {
            if (at == characters_.size() || isNewline(at))
            {
                wrapParagraph(start, at);
                start = at + 1;
            }
        }
        while (!lines_.empty() && isEmpty(lines_.back()))
        {
            lines_.pop_back();
        }
        std::size_t first = 0;
        while (first < lines_.size() && isEmpty(lines_[first]))
        {
            ++first;
        }
        return std::vector<Run>(
            lines_.begin() + static_cast<std::ptrdiff_t>(first),
            lines_.end());
    }

private:
    // Whether the character at this place is a space
    bool isSpace(std::size_t at) const
    {
        return characters_[at].bytes == " ";
    }

    // Whether the character at this place is a newline
    bool isNewline(std::size_t at) const
    {
        return characters_[at].bytes == "\n";
    }

    // Whether a line has no characters
    static bool isEmpty(const Run& run)
    {
        return run.begin == run.end;
    }

    // Whether the characters from one place to another fit the width
    bool fits(std::size_t from, std::size_t to) const
    {
        return before_[to] - before_[from] <= width_;
    }

    // Adds the lines that the paragraph from one place to another takes:
    // as many words on each as fit, with the spaces between them, a word
    // too wide for a line of its own broken where it must be, and one empty
    // line if it has no words
    void wrapParagraph(std::size_t from, std::size_t to)
    {
        bool hasWords = false;
        bool open = false;
        Run line;
        std::size_t at = from;
        while (at < to)
        {
            while (at < to && isSpace(at))
            {
                ++at;
            }
            if (at == to)
            {
                break;
            }
            const std::size_t start = at;
            while (at < to && !isSpace(at))
            {
                ++at;
            }
            hasWords = true;

            // The word joins the line, with the spaces before it, if it fits
            if (open && fits(line.begin, at))
            {
                line.end = at;
                continue;
            }
            if (open)
            {
                lines_.push_back(line);
                open = false;
            }

            // Or else it starts a line of its own, and when it's too wide
            // for one, it fills lines with as many characters as fit, at
            // least one each
            std::size_t rest = start;
            while (rest < at && !fits(rest, at))
            {
                std::size_t fit = rest + 1;
                while (fit < at && fits(rest, fit + 1))
                {
                    ++fit;
                }
                lines_.push_back(Run{rest, fit});
                rest = fit;
            }
            if (rest < at)
            {
                line = Run{rest, at};
                open = true;
            }
        }
        if (open)
        {
            lines_.push_back(line);
        }
        else if (!hasWords)
        {
            lines_.push_back(Run{from, from});
        }
    }

    const std::vector<Character>& characters_;
    const std::vector<int>& before_;
    int width_ = 0;
    std::vector<Run> lines_;
};

// A line's characters as spans: one for each run of them from the same
// span, with that span's color and weight
std::vector<Span> spansOf(const std::vector<Character>& characters,
                          const Run& run, const std::vector<Span>& spans)
{
    std::vector<Span> pieces;
    for (std::size_t at = run.begin; at < run.end; ++at)
    {
        const std::size_t span = characters[at].span;
        if (at == run.begin || characters[at - 1].span != span)
        {
            pieces.push_back(Span{"", spans[span].color, spans[span].weight});
        }
        pieces.back().text += characters[at].bytes;
    }
    return pieces;
}

}

int RecordingCanvas::lineWidth(const std::string& text, TextSize size,
                               Weight) const
{
    return static_cast<int>(characterCount(text)) * characterWidth(size);
}

int RecordingCanvas::lineWidth(const std::vector<Span>& spans,
                               TextSize size) const
{
    int width = 0;
    for (const Span& span : spans)
    {
        width += lineWidth(span.text, size, span.weight);
    }
    return width;
}

int RecordingCanvas::lineHeight(TextSize size) const
{
    return fontSize(size) * 4 / 3;
}

std::vector<std::string> RecordingCanvas::wrapText(const std::string& text,
                                                   int width, TextSize size,
                                                   Weight weight) const
{
    std::vector<std::string> lines;
    for (const std::vector<Span>& line :
         wrapSpans({Span{text, Color{}, weight}}, width, size))
    {
        lines.push_back(textOf(line));
    }
    return lines;
}

std::vector<std::vector<Span>> RecordingCanvas::wrapSpans(
    const std::vector<Span>& spans, int width, TextSize size) const
{
    // The widths of the characters before each place, each character as
    // wide as lineWidth() says in its span's weight
    const std::vector<Character> characters = charactersOf(spans);
    std::vector<int> before(characters.size() + 1, 0);
    for (std::size_t at = 0; at < characters.size(); ++at)
    {
        before[at + 1] =
            before[at] + lineWidth(characters[at].bytes, size,
                                   spans[characters[at].span].weight);
    }

    std::vector<std::vector<Span>> lines;
    for (const Run& line : Wrapping(characters, before, width).lines())
    {
        lines.push_back(spansOf(characters, line, spans));
    }
    return lines;
}

}
