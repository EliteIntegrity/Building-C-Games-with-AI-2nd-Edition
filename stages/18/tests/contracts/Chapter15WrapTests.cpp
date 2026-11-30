// Chapter 15's tests of how the recording canvas measures text, by its own
// rules, which stand in for the real canvas's font, and of how it wraps
// text, by the rules in Canvas.h. The examples' widths and lines follow
// from the recording canvas's rules, and checkMeasuring() and
// checkWrapping(), in TextCheck.h, check Canvas.h's rules themselves,
// measuring with the canvas's own widths, so they'd hold whatever the font
#include <string>    // std::string, for text
#include <vector>    // std::vector, for texts, spans and lines
#include "doctest/doctest.h"
#include "RecordingCanvas.h"
#include "TextCheck.h"

using namespace screen::draw;

// The colors these tests' spans are in
constexpr Color TEXT = {230, 220, 200};
constexpr Color GOLD = {200, 168, 104};

// How wide a character is at Small on the recording canvas: 3/5 of 20
constexpr int SMALL_CHARACTER = 12;

// The lines that the recording canvas wraps this text into, at this width,
// at Small and in Light, as linesText() writes them, as in "[Deal 3]
// [damage]"
static std::string wrapped(const std::string& text, int width)
{
    const RecordingCanvas canvas;
    return linesText(
        canvas.wrapText(text, width, TextSize::Small, Weight::Light));
}

// What the recording canvas measures at each size: a character's width
// and a line's height
struct Measures
{
    TextSize size = TextSize::Small;
    int character = 0;
    int line = 0;
};

TEST_CASE("The recording canvas measures by its own rules, which stand in "
          "for the font's")
{
    // Every character is 3/5 of its font's size wide, a space too, in
    // either weight, and a line is 4/3 of its font's size tall, rounded
    // down, as Roboto Mono's are, near enough
    const RecordingCanvas canvas;
    const Measures sizes[] = {{TextSize::Tiny, 9, 20},
                              {TextSize::Small, 12, 26},
                              {TextSize::Medium, 15, 33},
                              {TextSize::Large, 21, 46},
                              {TextSize::Huge, 30, 66}};
    for (const Measures& measures : sizes)
    {
        CAPTURE(fontSize(measures.size));
        CHECK(measures.character == fontSize(measures.size) * 3 / 5);
        CHECK(measures.line == fontSize(measures.size) * 4 / 3);
        for (const Weight weight : {Weight::Light, Weight::SemiBold})
        {
            CHECK(canvas.lineWidth("a", measures.size, weight) ==
                  measures.character);
            CHECK(canvas.lineWidth(" ", measures.size, weight) ==
                  measures.character);
            CHECK(canvas.lineWidth("Pick Swing", measures.size, weight) ==
                  10 * measures.character);
            CHECK(canvas.lineWidth("", measures.size, weight) == 0);
        }
        CHECK(canvas.lineHeight(measures.size) == measures.line);
    }
}

TEST_CASE("A whole UTF-8 character is one character, however many bytes "
          "it takes")
{
    const RecordingCanvas canvas;
    CHECK(canvas.lineWidth("×", TextSize::Small, Weight::Light) ==
          SMALL_CHARACTER);
    CHECK(canvas.lineWidth("—", TextSize::Small, Weight::Light) ==
          SMALL_CHARACTER);
    CHECK(canvas.lineWidth("Café", TextSize::Small, Weight::Light) ==
          4 * SMALL_CHARACTER);
}

TEST_CASE("A line of spans is as wide as its spans together")
{
    const RecordingCanvas canvas;
    const std::vector<Span> spans = {
        {"Swoop 3", TEXT}, {" + ", TEXT}, {"Might 2", GOLD, Weight::SemiBold}};
    CHECK(canvas.lineWidth(spans, TextSize::Small) == 17 * SMALL_CHARACTER);
    CHECK(canvas.lineWidth(spans, TextSize::Tiny) == 17 * 9);
    CHECK(canvas.lineWidth(spans, TextSize::Small) ==
          canvas.lineWidth("Swoop 3", TextSize::Small, Weight::Light) +
              canvas.lineWidth(" + ", TextSize::Small, Weight::Light) +
              canvas.lineWidth("Might 2", TextSize::Small,
                               Weight::SemiBold));
    CHECK(canvas.lineWidth(std::vector<Span>{}, TextSize::Small) == 0);
    CHECK(canvas.lineWidth(std::vector<Span>{{"", GOLD}}, TextSize::Small) ==
          0);
}

TEST_CASE("The recording canvas measures by the rules that hold whatever "
          "the font")
{
    // No text is 0 wide, more text is never narrower, nor is text at a
    // bigger size, spans are as wide as they are together, and a line is
    // taller at each bigger size
    const RecordingCanvas canvas;
    for (const std::string text :
         {"", "x", "Pick Swing", "  Gain 2 Guard.  ", "Swoop ×2 — Café",
          "Set the Light to 10, and every enemy is Exposed for 1 turn"})
    {
        CAPTURE(text);
        checkMeasuring(canvas, text);
    }
}

TEST_CASE("Text that fits on a line stays on one line")
{
    // "Deal 5 damage" is 13 characters, 156 units at Small
    CHECK(wrapped("Deal 5 damage", 156) == "[Deal 5 damage]");
    CHECK(wrapped("Deal 5 damage", 1000) == "[Deal 5 damage]");
    CHECK(wrapped("Deal 5 damage", 155) == "[Deal 5] [damage]");
    CHECK(wrapped("x", 12) == "[x]");
}

TEST_CASE("Text breaks at spaces, after as many words as fit")
{
    // 120 units is 10 characters at Small, and 119 is 9
    CHECK(wrapped("Deal 3 damage and apply 3 Bleed", 120) ==
          "[Deal 3] [damage and] [apply 3] [Bleed]");
    CHECK(wrapped("Deal 3 damage and apply 3 Bleed", 119) ==
          "[Deal 3] [damage] [and apply] [3 Bleed]");

    // Canvas.h's own example: wrapped to the width of "Deal 3 dam"
    const RecordingCanvas canvas;
    const int width =
        canvas.lineWidth("Deal 3 dam", TextSize::Small, Weight::Light);
    CHECK(wrapped("Deal 3 damage", width) == "[Deal 3] [damage]");
}

TEST_CASE("The spaces where text breaks are dropped, and the rest stay as "
          "they are")
{
    CHECK(wrapped("  Deal  5   damage  ", 600) == "[Deal  5   damage]");
    CHECK(wrapped("Deal  5   damage", 7 * SMALL_CHARACTER) ==
          "[Deal  5] [damage]");
    CHECK(wrapped("Deal 5     damage", 7 * SMALL_CHARACTER) ==
          "[Deal 5] [damage]");

    // The spaces before a word count toward whether it fits
    CHECK(wrapped("a    b", 5 * SMALL_CHARACTER) == "[a] [b]");
    CHECK(wrapped("a    b", 6 * SMALL_CHARACTER) == "[a    b]");
}

TEST_CASE("A word too wide for a line of its own is broken where it must "
          "be")
{
    // 60 units is 5 characters at Small, and 59 is 4. Each line holds as
    // many of the word's characters as fit
    CHECK(wrapped("Unbreakable", 60) == "[Unbre] [akabl] [e]");
    CHECK(wrapped("Unbreakable", 59) == "[Unbr] [eaka] [ble]");

    // The rest of it starts the next line, where the words after it may
    // join it
    CHECK(wrapped("Unbreakable ok", 60) == "[Unbre] [akabl] [e ok]");
    CHECK(wrapped("Unbreakable okay", 60) == "[Unbre] [akabl] [e] [okay]");

    // It starts a line of its own, rather than filling the end of one
    CHECK(wrapped("Go Unbreakable", 60) == "[Go] [Unbre] [akabl] [e]");

    // and a word that fits on a line of its own is never broken
    CHECK(wrapped("ab cde", 4 * SMALL_CHARACTER) == "[ab] [cde]");
    CHECK(wrapped("abcde fghij", 60) == "[abcde] [fghij]");
}

TEST_CASE("Every line holds at least one character, however narrow the "
          "width")
{
    CHECK(wrapped("ab c", SMALL_CHARACTER - 1) == "[a] [b] [c]");
    CHECK(wrapped("ab c", 0) == "[a] [b] [c]");
    CHECK(wrapped("ab c", -SMALL_CHARACTER) == "[a] [b] [c]");
}

TEST_CASE("A newline always ends a line, and two leave an empty one "
          "between")
{
    CHECK(wrapped("Rest\nHeal 15", 600) == "[Rest] [Heal 15]");
    CHECK(wrapped("Rest\n\nHeal 15", 600) == "[Rest] [] [Heal 15]");
    CHECK(wrapped("Rest\n\n\nHeal", 600) == "[Rest] [] [] [Heal]");

    // Spaces next to a newline are dropped, so a line of only spaces is an
    // empty one
    CHECK(wrapped("Rest \n Heal", 600) == "[Rest] [Heal]");
    CHECK(wrapped("Rest\n  \nHeal", 600) == "[Rest] [] [Heal]");

    // and the lines never start or end with an empty one
    CHECK(wrapped("\n\nRest\n", 600) == "[Rest]");
    CHECK(wrapped(" \n Rest \n\n", 600) == "[Rest]");
}

TEST_CASE("Text with no words takes no lines")
{
    const RecordingCanvas canvas;
    for (const std::string text : {"", " ", "   ", "\n", " \n \n "})
    {
        CAPTURE(text);
        CHECK(canvas.wrapText(text, 600, TextSize::Small, Weight::Light)
                  .empty());
        CHECK(canvas.wrapText(text, 0, TextSize::Small, Weight::Light)
                  .empty());
    }
}

TEST_CASE("Wrapping never splits a UTF-8 character")
{
    CHECK(wrapped("——————", 3 * SMALL_CHARACTER) == "[———] [———]");
    CHECK(wrapped("Café au lait", 4 * SMALL_CHARACTER) ==
          "[Café] [au] [lait]");
    CHECK(wrapped("×××", 0) == "[×] [×] [×]");
}

TEST_CASE("The recording canvas wraps text by the rules at every width")
{
    // Card text, spaces in odd places, a word too wide, newlines, UTF-8,
    // and text with no words, at Small in Light and at Huge in SemiBold.
    // Every line the recording canvas measures is a whole number of
    // characters wide, so a width wraps as the multiple of a character's
    // width at or below it does, and only the widths either side of each
    // multiple can wrap differently: each multiple, and one unit less, up
    // to wider than the whole text
    const RecordingCanvas canvas;
    const std::vector<std::string> texts = {
        "Deal 3 damage and apply 3 Bleed",
        "Set the Light to 10, and every enemy is Exposed for 1 turn. Used up",
        "  Gain 2 Guard.  Kept  ",
        "Some words, like Supercalifragilistic, are too wide",
        "Rest\n\nHeal 15 health\n",
        "\n  a  \n\n bb \n",
        "Swoop ×2 — then Might",
        "x",
        ""};
    const TextSize sizes[] = {TextSize::Small, TextSize::Huge};
    const Weight weights[] = {Weight::Light, Weight::SemiBold};
    for (const std::string& text : texts)
    {
        for (int style = 0; style < 2; ++style)
        {
            const TextSize size = sizes[style];
            const Weight weight = weights[style];
            const int character = canvas.lineWidth("x", size, weight);
            const int whole = canvas.lineWidth(text, size, weight);
            for (int width = 0; width <= whole + character;
                 width += character)
            {
                for (const int near : {width - 1, width})
                {
                    CAPTURE(text);
                    CAPTURE(near);
                    CAPTURE(fontSize(size));
                    checkWrapping(canvas, text, near, size, weight);
                }
            }
        }
    }
}

TEST_CASE("The recording canvas wraps text by the rules at each width in "
          "turn")
{
    // One text, at every width from none to wider than it all
    const RecordingCanvas canvas;
    const std::string text = "Deal 3 damage, twice. Unbreakableness  ends";
    const int whole = canvas.lineWidth(text, TextSize::Small, Weight::Light);
    for (int width = -2; width <= whole + 2; ++width)
    {
        CAPTURE(width);
        checkWrapping(canvas, text, width, TextSize::Small, Weight::Light);
    }
}