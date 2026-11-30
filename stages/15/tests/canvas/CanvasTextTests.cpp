// The real canvas's text, checked in its own harness: that it measures and
// wraps by the rules in Canvas.h, with the contract's own checks in
// TextCheck.h, which measure only with the canvas's widths, since its
// wrapping is its own, as TextWrap.h has it; and that it measures Roboto
// Mono as the recording canvas does, so a screen laid out in a test is laid
// out the same in the game
#include <cstddef>   // std::size_t, for cutting text into spans
#include <cstdlib>   // std::abs, for how far apart two heights are
#include <string>    // std::string, for text
#include <vector>    // std::vector, for texts, spans and lines
#include "doctest/doctest.h"
#include "CanvasHelpers.h"
#include "../contracts/RecordingCanvas.h"
#include "../contracts/TextCheck.h"

using namespace screen::draw;

// The colors these tests' spans are in
constexpr Color TEXT = {230, 220, 200};
constexpr Color GOLD = {200, 168, 104};
constexpr Color RED = {200, 60, 50};

// A size of text, and a weight to check it in
struct Style
{
    TextSize size = TextSize::Small;
    Weight weight = Weight::Light;
};

// Every size, from the smallest, each with a weight, so that every size and
// both weights are checked
constexpr Style STYLES[] = {{TextSize::Tiny, Weight::Light},
                            {TextSize::Small, Weight::SemiBold},
                            {TextSize::Medium, Weight::Light},
                            {TextSize::Large, Weight::SemiBold},
                            {TextSize::Huge, Weight::Light}};

// The texts these tests wrap: card text, spaces in odd places, a word too
// wide, newlines, UTF-8, and text with no words
const std::vector<std::string> TEXTS = {
    "Deal 3 damage and apply 3 Bleed",
    "Set the Light to 10, and every enemy is Exposed for 1 turn. Used up",
    "  Gain 2 Guard.  Kept  ",
    "Some words, like Supercalifragilistic, are too wide",
    "Rest\n\nHeal 15 health\n",
    "\n  a  \n\n bb \n",
    "Swoop ×2 — then Might",
    "x",
    ""};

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

TEST_CASE("The real canvas opens Roboto Mono in both weights at every size")
{
    Fonts fonts = openFonts();
    CHECK(fonts.isOpen());
    for (const Style& style : STYLES)
    {
        CAPTURE(fontSize(style.size));
        CHECK(fonts.font(style.size, Weight::Light) != nullptr);
        CHECK(fonts.font(style.size, Weight::SemiBold) != nullptr);
    }

    // and fonts that aren't open measure nothing
    const Fonts closed;
    CHECK_FALSE(closed.isOpen());
    CHECK(closed.lineWidth("Pick Swing", TextSize::Small, Weight::Light) ==
          0);
    CHECK(closed.lineHeight(TextSize::Small) == 0);
}

TEST_CASE("The real canvas measures by the rules that hold whatever the font")
{
    const SdlCanvas& canvas = measuringCanvas();
    for (const std::string text :
         {"", "x", "Pick Swing", "  Gain 2 Guard.  ",
          "Swoop ×2 — Café",
          "Set the Light to 10, and every enemy is Exposed for 1 turn"})
    {
        CAPTURE(text);
        checkMeasuring(canvas, text);
    }
}

TEST_CASE("The real canvas measures Roboto Mono as the recording canvas does")
{
    // Every character of Roboto Mono, in both weights, is 3/5 of its size
    // wide, as the recording canvas measures every character, and a line is
    // within a unit of the recording canvas's 4/3 of its size
    const SdlCanvas& real = measuringCanvas();
    const RecordingCanvas recording;
    for (const Style& style : STYLES)
    {
        CAPTURE(fontSize(style.size));
        for (const Weight weight : {Weight::Light, Weight::SemiBold})
        {
            for (const std::string& text : TEXTS)
            {
                CAPTURE(text);
                CHECK(real.lineWidth(text, style.size, weight) ==
                      recording.lineWidth(text, style.size, weight));
            }
        }
        CHECK(std::abs(real.lineHeight(style.size) -
                       recording.lineHeight(style.size)) <= 1);
    }
}

TEST_CASE("The real canvas wraps text by the rules at every width")
{
    // Every line the real canvas measures is a whole number of characters
    // wide, as the recording canvas's are, so only the widths either side
    // of each multiple of a character's width can wrap differently: each
    // multiple, and one unit less, up to wider than the whole text
    const SdlCanvas& canvas = measuringCanvas();
    for (const std::string& text : TEXTS)
    {
        for (const Style& style : STYLES)
        {
            const int character = canvas.lineWidth("x", style.size,
                                                   style.weight);
            const int whole = canvas.lineWidth(text, style.size,
                                               style.weight);
            for (int width = 0; width <= whole + character;
                 width += character)
            {
                for (const int near : {width - 1, width})
                {
                    CAPTURE(text);
                    CAPTURE(near);
                    CAPTURE(fontSize(style.size));
                    checkWrapping(canvas, text, near, style.size,
                                  style.weight);
                }
            }
        }
    }
}

TEST_CASE("The real canvas wraps text by the rules at each width in turn")
{
    const SdlCanvas& canvas = measuringCanvas();
    const std::string text = "Deal 3 damage, twice. Unbreakableness  ends";
    const int whole = canvas.lineWidth(text, TextSize::Small, Weight::Light);
    for (int width = -2; width <= whole + 2; ++width)
    {
        CAPTURE(width);
        checkWrapping(canvas, text, width, TextSize::Small, Weight::Light);
    }
}

TEST_CASE("The real canvas wraps spans by the rules at every width")
{
    const SdlCanvas& canvas = measuringCanvas();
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
    for (const TextSize size : {TextSize::Tiny, TextSize::Medium})
    {
        const int character = canvas.lineWidth("x", size, Weight::Light);
        for (const std::vector<Span>& spans : samples)
        {
            const int whole = canvas.lineWidth(spans, size);
            for (int width = 0; width <= whole + character;
                 width += character)
            {
                for (const int near : {width - 1, width})
                {
                    CAPTURE(textOf(spans));
                    CAPTURE(near);
                    CAPTURE(fontSize(size));
                    checkSpanWrapping(canvas, spans, near, size);
                }
            }
        }
    }
}

TEST_CASE("The real canvas wraps just as the recording canvas does")
{
    // Its widths are the recording canvas's, so a screen's text wraps into
    // the same lines in the game as in its tests
    const SdlCanvas& real = measuringCanvas();
    const RecordingCanvas recording;
    for (const std::string& text : TEXTS)
    {
        for (int width = 0; width <= 40 * 12; width += 6)
        {
            CAPTURE(text);
            CAPTURE(width);
            CHECK(linesText(real.wrapText(text, width, TextSize::Small,
                                          Weight::Light)) ==
                  linesText(recording.wrapText(text, width, TextSize::Small,
                                               Weight::Light)));
        }
    }
}
