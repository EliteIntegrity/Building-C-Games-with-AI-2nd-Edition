// Chapter 15's tests of how the recording canvas wraps a line of spans, by
// the rules in Canvas.h: as its text together wraps, with each line holding
// its pieces of the spans, in their colors and weights. The examples' lines
// follow from the recording canvas's widths, and checkSpanWrapping(), in
// TextCheck.h, checks the rules themselves, whatever the font
#include <cstddef>   // std::size_t, for places in text
#include <string>    // std::string, for text
#include <vector>    // std::vector, for spans and lines
#include "doctest/doctest.h"
#include "RecordingCanvas.h"
#include "TextCheck.h"

using namespace screen::draw;

// The colors these tests' spans are in
constexpr Color TEXT = {230, 220, 200};
constexpr Color GOLD = {200, 168, 104};
constexpr Color RED = {200, 60, 50};

// How wide a character is at Small on the recording canvas: 3/5 of 20
constexpr int SMALL_CHARACTER = 12;

// Lines of spans, as wrapSpans() gives them
using Lines = std::vector<std::vector<Span>>;

// The lines that the recording canvas wraps these spans into, at this width
// and at Small
static Lines wrapped(const std::vector<Span>& spans, int width)
{
    const RecordingCanvas canvas;
    return canvas.wrapSpans(spans, width, TextSize::Small);
}

// The text cut into spans of this many bytes each, the last perhaps fewer,
// in turn Light in one color and SemiBold in another
static std::vector<Span> cutInto(const std::string& text, std::size_t bytes)
{
    std::vector<Span> spans;
    for (std::size_t at = 0; at < text.size(); at += bytes)
    {
        const bool bold = spans.size() % 2 == 1;
        spans.push_back(Span{text.substr(at, bytes), bold ? GOLD : TEXT,
                             bold ? Weight::SemiBold : Weight::Light});
    }
    return spans;
}

TEST_CASE("Spans that fit on a line stay on one line, as they were")
{
    // "Swoop 3 + Might 2" is 17 characters, 204 units at Small
    const std::vector<Span> spans = {
        {"Swoop 3", TEXT}, {" + ", TEXT}, {"Might 2", GOLD, Weight::SemiBold}};
    CHECK(wrapped(spans, 600) == Lines{spans});
    CHECK(wrapped(spans, 17 * SMALL_CHARACTER) == Lines{spans});

    // and spaces between words on a line stay in their own spans
    const std::vector<Span> spaced = {
        {"Deal", TEXT}, {"  ", RED}, {"5", GOLD, Weight::SemiBold}};
    CHECK(wrapped(spaced, 600) == Lines{spaced});
}

TEST_CASE("A span broken between lines has a piece on each, in its color "
          "and weight")
{
    // 120 units is 10 characters at Small
    const std::vector<Span> spans = {
        {"Deal ", TEXT},
        {"5", RED, Weight::SemiBold},
        {" damage, then draw a card", TEXT}};
    CHECK(wrapped(spans, 120) ==
          Lines{{{"Deal ", TEXT}, {"5", RED, Weight::SemiBold}},
                {{"damage,", TEXT}},
                {{"then draw", TEXT}},
                {{"a card", TEXT}}});

    // and one line too narrow for "Swoop 3 + Might 2" breaks "Might 2"
    const std::vector<Span> swoop = {
        {"Swoop 3", TEXT}, {" + ", TEXT}, {"Might 2", GOLD, Weight::SemiBold}};
    CHECK(wrapped(swoop, 17 * SMALL_CHARACTER - 1) ==
          Lines{{{"Swoop 3", TEXT},
                 {" + ", TEXT},
                 {"Might", GOLD, Weight::SemiBold}},
                {{"2", GOLD, Weight::SemiBold}}});
}

TEST_CASE("A word can be made of pieces of more than one span, and stays "
          "whole")
{
    // "Might," is one word, though its comma is another span's, so it
    // stays on one line, as 72 units, 6 characters, have room for
    const std::vector<Span> spans = {{"Might", GOLD, Weight::SemiBold},
                                     {", Bleed", TEXT}};
    CHECK(wrapped(spans, 6 * SMALL_CHARACTER) ==
          Lines{{{"Might", GOLD, Weight::SemiBold}, {",", TEXT}},
                {{"Bleed", TEXT}}});
}

TEST_CASE("A word of more than one span too wide for a line is broken where "
          "it must be")
{
    // 60 units, 5 characters, have no room for "Might,", so its comma goes
    // to the next line, where "Bleed" can't join it
    const std::vector<Span> spans = {{"Might", GOLD, Weight::SemiBold},
                                     {", Bleed", TEXT}};
    CHECK(wrapped(spans, 5 * SMALL_CHARACTER) ==
          Lines{{{"Might", GOLD, Weight::SemiBold}},
                {{",", TEXT}},
                {{"Bleed", TEXT}}});

    // and a line broken in a word can end in the middle of a span
    const std::vector<Span> word = {{"Abc", GOLD, Weight::SemiBold},
                                    {"defgh", TEXT}};
    CHECK(wrapped(word, 4 * SMALL_CHARACTER) ==
          Lines{{{"Abc", GOLD, Weight::SemiBold}, {"d", TEXT}},
                {{"efgh", TEXT}}});
}

TEST_CASE("The spaces where spans break are dropped, even a span of nothing "
          "else")
{
    // 84 units is 7 characters at Small, which "Swoop 3" fills
    const std::vector<Span> spans = {{"Swoop 3", TEXT},
                                     {" ", TEXT},
                                     {"Might 2", GOLD, Weight::SemiBold}};
    CHECK(wrapped(spans, 7 * SMALL_CHARACTER) ==
          Lines{{{"Swoop 3", TEXT}}, {{"Might 2", GOLD, Weight::SemiBold}}});

    const std::vector<Span> trailing = {{"  Deal ", TEXT},
                                        {"5  ", RED, Weight::SemiBold}};
    CHECK(wrapped(trailing, 600) ==
          Lines{{{"Deal ", TEXT}, {"5", RED, Weight::SemiBold}}});
}

TEST_CASE("No line holds an empty span")
{
    const std::vector<Span> spans = {
        {"", TEXT}, {"Hello", GOLD, Weight::SemiBold}, {"", RED}};
    CHECK(wrapped(spans, 600) ==
          Lines{{{"Hello", GOLD, Weight::SemiBold}}});
}

TEST_CASE("A newline in a span ends the line, and an empty line has no "
          "spans")
{
    CHECK(wrapped({{"Rest\n", TEXT}, {"Heal 15", GOLD, Weight::SemiBold}},
                  600) ==
          Lines{{{"Rest", TEXT}}, {{"Heal 15", GOLD, Weight::SemiBold}}});
    CHECK(wrapped({{"Rest", TEXT},
                   {"\n\n", RED},
                   {"Heal", GOLD, Weight::SemiBold}},
                  600) == Lines{{{"Rest", TEXT}},
                                {},
                                {{"Heal", GOLD, Weight::SemiBold}}});
}

TEST_CASE("Spans with no words take no lines")
{
    CHECK(wrapped({}, 600).empty());
    CHECK(wrapped({{" ", TEXT}, {"\n", RED}, {"", GOLD}}, 600).empty());
    CHECK(wrapped({{"", TEXT}}, 0).empty());
}

TEST_CASE("On the recording canvas, spans wrap just as their text does")
{
    // Its two weights are equally wide, so however text is cut into spans
    // of either weight, its lines are the same
    const RecordingCanvas canvas;
    const std::vector<std::string> texts = {
        "Deal 3 damage and apply 3 Bleed",
        "  Gain 2 Guard.  Kept  ",
        "Some words, like Supercalifragilistic, are too wide",
        "Rest\n\nHeal 15 health\n"};
    for (const std::string& text : texts)
    {
        for (const int bytes : {1, 3, 100})
        {
            const std::vector<Span> spans =
                cutInto(text, static_cast<std::size_t>(bytes));
            for (int width = 0; width <= 30 * SMALL_CHARACTER;
                 width += SMALL_CHARACTER)
            {
                CAPTURE(text);
                CAPTURE(bytes);
                CAPTURE(width);
                std::vector<std::string> lines;
                for (const std::vector<Span>& line :
                     canvas.wrapSpans(spans, width, TextSize::Small))
                {
                    lines.push_back(textOf(line));
                }
                CHECK(linesText(lines) ==
                      linesText(canvas.wrapText(text, width, TextSize::Small,
                                                Weight::Light)));
            }
        }
    }
}

TEST_CASE("The recording canvas wraps spans by the rules at every width")
{
    // Spans of every kind above, and card text cut into spans, checked at
    // each multiple of a character's width, and one unit less, the widths
    // that can wrap differently on the recording canvas
    const RecordingCanvas canvas;
    std::vector<std::vector<Span>> samples = {
        {{"Deal ", TEXT},
         {"5", RED, Weight::SemiBold},
         {" damage, then draw a card", TEXT}},
        {{"Swoop 3", TEXT}, {" ", TEXT}, {"Might 2", GOLD, Weight::SemiBold}},
        {{"Might", GOLD, Weight::SemiBold}, {", Bleed", TEXT}},
        {{"", TEXT}, {"Hello", GOLD, Weight::SemiBold}, {"", RED}},
        {{"Rest", TEXT}, {"\n\n", RED}, {"Heal", GOLD, Weight::SemiBold}},
        {{"  Deal ", TEXT}, {"5  ", RED, Weight::SemiBold}},
        {{"Swoop ×2", TEXT}, {" — ", RED}, {"then", GOLD, Weight::SemiBold}},
        {{" ", TEXT}, {"\n", RED}},
        {}};
    for (const int bytes : {1, 3, 4})
    {
        samples.push_back(cutInto(
            "Set the Light to 10, and every enemy is Exposed. Used up",
            static_cast<std::size_t>(bytes)));
    }
    for (const std::vector<Span>& spans : samples)
    {
        const int whole = canvas.lineWidth(spans, TextSize::Small);
        for (int width = 0; width <= whole + SMALL_CHARACTER;
             width += SMALL_CHARACTER)
        {
            for (const int near : {width - 1, width})
            {
                CAPTURE(textOf(spans));
                CAPTURE(near);
                checkSpanWrapping(canvas, spans, near, TextSize::Small);
            }
        }
    }
}
