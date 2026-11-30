// How a canvas wraps spans, by the rules in Canvas.h, with its own widths,
// as TextWrap.h says. It works on the spans' characters, each a whole UTF-8
// character from one span, and measures any run of them as the pieces of
// the spans it falls in, each measured whole
#include "TextWrap.h"
#include <cstddef>   // std::size_t, for places among the characters

namespace screen::draw
{

namespace
{

// One character of the spans' text: which span it's from, and where its
// bytes start and end in that span's text
struct Character
{
    std::size_t span = 0;
    std::size_t begin = 0;
    std::size_t end = 0;
};

// A line, as the places among the characters of its first one and of the
// one after its last. An empty line has none, so its two places are the same
struct Run
{
    std::size_t begin = 0;
    std::size_t end = 0;
};

// Whether a byte carries on a UTF-8 character, rather than starting one
bool carriesOn(char byte)
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= 0x80 && value <= 0xBF;
}

// The spans' characters, in order. A span's characters are its own, so a
// byte that would carry on a character, at the start of a span, starts one
std::vector<Character> charactersOf(const std::vector<Span>& spans)
{
    std::vector<Character> characters;
    for (std::size_t span = 0; span < spans.size(); ++span)
    {
        const std::string& text = spans[span].text;
        for (std::size_t at = 0; at < text.size(); ++at)
        {
            if (at > 0 && carriesOn(text[at]))
            {
                characters.back().end = at + 1;
            }
            else
            {
                characters.push_back(Character{span, at, at + 1});
            }
        }
    }
    return characters;
}

// Wraps one line of spans into the lines it takes at a width, a paragraph
// at a time, a paragraph being the text up to a newline or the end
class Wrapper
{
public:
    // Wraps these spans to this width, measuring with pieceWidth()
    Wrapper(const std::vector<Span>& spans, int width,
            const PieceWidth& pieceWidth)
        : spans_(spans), characters_(charactersOf(spans)), width_(width),
          pieceWidth_(pieceWidth)
    {
    }

    // The lines: each paragraph's, or an empty line for a paragraph with no
    // words, but with no empty line at the start or the end
    std::vector<Run> lines()
    {
        lines_.clear();
        std::size_t start = 0;
        for (std::size_t at = 0; at <= characters_.size(); ++at)
        {
            if (at == characters_.size() || isNewline(at))
            {
                wrapParagraph(start, at);
                start = at + 1;
            }
        }
        std::size_t first = 0;
        std::size_t last = lines_.size();
        while (first < last && isEmpty(lines_[first]))
        {
            ++first;
        }
        while (last > first && isEmpty(lines_[last - 1]))
        {
            --last;
        }
        return std::vector<Run>(
            lines_.begin() + static_cast<std::ptrdiff_t>(first),
            lines_.begin() + static_cast<std::ptrdiff_t>(last));
    }

    // The pieces of the spans that a line's characters fall in, in order,
    // one for each span it touches, with that span's color and weight
    std::vector<Span> pieces(const Run& run) const
    {
        std::vector<Span> found;
        std::size_t at = run.begin;
        while (at < run.end)
        {
            const std::size_t last = lastInSpan(at, run.end);
            const Span& span = spans_[characters_[at].span];
            found.push_back(Span{textOf(at, last), span.color, span.weight});
            at = last + 1;
        }
        return found;
    }

private:
    // Whether the character at this place is this one byte
    bool isByte(std::size_t at, char byte) const
    {
        const Character& character = characters_[at];
        return character.end - character.begin == 1 &&
               spans_[character.span].text[character.begin] == byte;
    }

    // Whether the character at this place is a space
    bool isSpace(std::size_t at) const
    {
        return isByte(at, ' ');
    }

    // Whether the character at this place is a newline
    bool isNewline(std::size_t at) const
    {
        return isByte(at, '\n');
    }

    // Whether a line has no characters
    static bool isEmpty(const Run& run)
    {
        return run.begin == run.end;
    }

    // The place of the last character, from this one up to the end, before
    // the end or another span
    std::size_t lastInSpan(std::size_t at, std::size_t end) const
    {
        std::size_t last = at;
        while (last + 1 < end &&
               characters_[last + 1].span == characters_[at].span)
        {
            ++last;
        }
        return last;
    }

    // The text of the characters from this one to that one, both in the
    // same span, the last included
    std::string textOf(std::size_t first, std::size_t last) const
    {
        const std::string& text = spans_[characters_[first].span].text;
        const std::size_t begin = characters_[first].begin;
        return text.substr(begin, characters_[last].end - begin);
    }

    // Whether the characters from one place up to another, the second not
    // included, fit the width on a line: whether their pieces of the spans,
    // each measured whole, are no wider than it together
    bool fits(std::size_t from, std::size_t to) const
    {
        int width = 0;
        std::size_t at = from;
        while (at < to)
        {
            const std::size_t last = lastInSpan(at, to);
            width += pieceWidth_(textOf(at, last),
                                 spans_[characters_[at].span].weight);
            at = last + 1;
        }
        return width <= width_;
    }

    // Adds the lines that the paragraph from one place up to another takes:
    // as many words on each as fit, with the spaces between them, a word too
    // wide for a line of its own broken where it must be, and one empty line
    // for a paragraph with no words
    void wrapParagraph(std::size_t from, std::size_t to)
    {
        bool hasWords = false;
        bool open = false;   // whether a line has words, and may take more
        Run line;
        std::size_t at = from;
        while (true)
        {
            while (at < to && isSpace(at))
            {
                ++at;
            }
            if (at == to)
            {
                break;
            }
            const std::size_t word = at;
            while (at < to && !isSpace(at))
            {
                ++at;
            }
            hasWords = true;

            // The word joins the open line, with the spaces before it, if
            // the line still fits with them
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

            // Or else it starts a line, and if it's too wide for a line of
            // its own, it fills lines with as many of its characters as fit,
            // never fewer than one, and its rest starts the next
            std::size_t rest = word;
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

    const std::vector<Span>& spans_;
    std::vector<Character> characters_;
    int width_ = 0;
    const PieceWidth& pieceWidth_;
    std::vector<Run> lines_;
};

}

std::vector<std::vector<Span>> wrapWithWidths(const std::vector<Span>& spans,
                                              int width,
                                              const PieceWidth& pieceWidth)
{
    Wrapper wrapper(spans, width, pieceWidth);
    std::vector<std::vector<Span>> lines;
    for (const Run& run : wrapper.lines())
    {
        lines.push_back(wrapper.pieces(run));
    }
    return lines;
}

}
