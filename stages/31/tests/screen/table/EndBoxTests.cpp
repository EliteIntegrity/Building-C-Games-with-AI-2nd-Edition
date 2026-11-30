// Our own tests of the owner's eleventh playtest's two changes to the card
// table: a won fight ends in a framed box, as a lost fight does, each box
// sized to its words and its button with even margins, and the caver's
// health words read whole over the mark of the damage to come; and of his
// twelfth's: the box in the middle of the screen, the final hand below it.
#include <algorithm>   // std::count, std::max and std::min, for margins
#include <cmath>       // std::pow, for a color's brightness
#include <cstddef>     // std::size_t, for places in the hand
#include <cstdlib>     // std::abs, for how near two margins are
#include <string>      // std::string, for the words drawn
#include <vector>      // std::vector, for calls and margins
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/Palette.h"
#include "SeamHelpers.h"

using namespace seams;
using Asked = CardTable::Asked;

namespace
{

// Long after a choice, when everything it did has played out
constexpr table::Ms LATER = 600000;

// How many times this text was drawn, among these
int timesIn(const std::vector<std::string>& texts, const std::string& text)
{
    return static_cast<int>(std::count(texts.begin(), texts.end(), text));
}

// How bright a color is to the eye, as the WCAG's relative luminance
double luminance(Color color)
{
    const auto channel = [](int value)
    {
        const double s = value / 255.0;
        return s <= 0.03928 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(color.r) + 0.7152 * channel(color.g) +
           0.0722 * channel(color.b);
}

// The contrast between two colors, as the WCAG measures it: 4.5 or more is
// what text needs to be read easily
double contrast(Color a, Color b)
{
    const double one = luminance(a);
    const double other = luminance(b);
    return (std::max(one, other) + 0.05) / (std::min(one, other) + 0.05);
}

// A fight's end as it's drawn once it's in: the table, the veil over it,
// the box's frame, its heading and the button that leaves the fight
struct End
{
    RecordingCanvas canvas;
    Call veil;
    Call frame;
    Call heading;
    Call button;
};

// The table, drawn long after a fight has ended this way, and the box at
// its end, found among what's drawn: the last fill of the whole screen,
// the one frame after it, edged at least 2 thick, the heading and the
// button's label
End endOf(CardTable& on, const rules::Fight& fight,
          const std::string& heading, const std::string& leave)
{
    End end;
    end.canvas = drawn(on, fight, START + LATER);
    for (const Call& call : end.canvas.callsOf(CallKind::FillBox))
    {
        end.veil = call.box == SCREEN ? call : end.veil;
    }
    int frames = 0;
    for (const Call& call : end.canvas.callsOf(CallKind::RoundedBox))
    {
        if (call.place > end.veil.place && call.thickness >= 2 &&
            call.edge.a == 255)
        {
            end.frame = call;
            ++frames;
        }
    }
    CHECK(frames == 1);
    const std::vector<Call> said = end.canvas.callsWithText(heading);
    REQUIRE(said.size() == 1);
    end.heading = said[0];
    const std::vector<Call> label = end.canvas.callsWithText(leave);
    REQUIRE(label.size() == 1);
    end.button = label[0];
    return end;
}

// A fight won with the first Pick Swing at a Pale Crawler left 1 health,
// on a table that saw it before, in a run or in practice
rules::Fight wonFight(CardTable& on, bool inRun)
{
    rules::FightSetup setup = setupWith(SWINGS_AND_BRACES, {"pale_crawler"});
    setup.takeBacks = !inRun;
    rules::Fight fight(realData().catalog, setup);
    choose(fight, rules::Choice::setHealth(1, 0));
    on.update(fight, 0);
    choose(fight, rules::Choice::play(0, 0));
    REQUIRE(fight.view().over);
    REQUIRE(fight.view().won);
    on.update(fight, START);
    return fight;
}

// A fight lost to The Unlit and a Drip Bat, the caver left 1 health and
// ending its turn, on a table that saw it before, in a run or in practice
rules::Fight lostFight(CardTable& on, bool inRun)
{
    rules::FightSetup setup =
        setupWith(SWINGS_AND_BRACES, {"unlit", "drip_bat"});
    setup.takeBacks = !inRun;
    rules::Fight fight(realData().catalog, setup);
    choose(fight, rules::Choice::setHealth(1, rules::NO_TARGET));
    on.update(fight, 0);
    choose(fight, rules::Choice::endTurn());
    REQUIRE(fight.view().over);
    REQUIRE_FALSE(fight.view().won);
    on.update(fight, START);
    return fight;
}

// A click at this point, long after the fight's end
Asked clickAt(CardTable& on, const rules::Fight& fight, Point point)
{
    on.press(point, fight, START + LATER);
    return on.release(point, fight, START + LATER);
}

// From playtest 12: whether what's drawn by this call is of the hand: a
// card's painting, as the hand's cards are drawn with theirs
bool ofTheHand(const Call& call)
{
    return call.kind == CallKind::Picture &&
           call.text.rfind("cards/", 0) == 0;
}

// How far a box's margins are from what's in it: its heading's letters,
// which stand the middle three quarters of an em of its line high, as
// Roboto Mono's capitals and tall letters do, and the button under them,
// in the order left, right, top, between and bottom
std::vector<int> marginsOf(const RecordingCanvas& canvas, const End& end)
{
    const Box ink = inkOf(canvas, end.heading);
    const int letters = fontSize(end.heading.size) * 3 / 4;
    const int top = ink.y + (ink.height - letters) / 2;
    const Box& frame = end.frame.box;
    const Box& button = end.button.box;
    return {std::min(ink.x, button.x) - frame.x,
            frame.x + frame.width -
                std::max(ink.x + ink.width, button.x + button.width),
            top - frame.y, button.y - (top + letters),
            frame.y + frame.height - (button.y + button.height)};
}

}

TEST_CASE("From playtest 11, a won fight ends as a lost one does: the table "
          "dimmed, and over it a framed \"You won\" with the button that "
          "leaves")
{
    const rules::Catalog& catalog = realData().catalog;
    for (const bool inRun : {true, false})
    {
        CAPTURE(inRun);
        const std::string leave = inRun ? "Continue" : "New Fight";
        CardTable won(catalog, leave);
        const rules::Fight fight = wonFight(won, inRun);
        const End end = endOf(won, fight, "You won", leave);
        CardTable lostOn(catalog, leave);
        const rules::Fight lostOne = lostFight(lostOn, inRun);
        const End lost = endOf(lostOn, lostOne, "You lost", leave);

        // No banner across the scene, but the table dimmed, the caver's
        // figure among it, and over it a box in the lost fight's style
        CHECK(timesIn(end.canvas.texts(), "You've won!") == 0);
        CHECK(end.veil.color.a > 0);
        CHECK(end.veil.color == lost.veil.color);
        const std::vector<Call> caver = end.canvas.callsOfPicture("caver");
        REQUIRE(caver.size() == 1);
        CHECK(caver[0].place < end.veil.place);
        CHECK(end.frame.color == lost.frame.color);
        CHECK(end.frame.edge == lost.frame.edge);
        CHECK(end.frame.thickness == lost.frame.thickness);
        CHECK(end.frame.radius == lost.frame.radius);
        CHECK(end.heading.size == lost.heading.size);
        CHECK(end.heading.weight == lost.heading.weight);
        CHECK(end.heading.color == screen::HEALING);
        CHECK(lost.heading.color == screen::DAMAGE);

        // in its place, in the middle, its heading and button in it
        const Box& frame = end.frame.box;
        CHECK(frame.y + frame.height ==
              lost.frame.box.y + lost.frame.box.height);
        CHECK(frame.x + frame.width / 2 ==
              lost.frame.box.x + lost.frame.box.width / 2);
        CHECK(frame.x + frame.width / 2 == SCREEN_WIDTH / 2);
        for (const Call* in : {&end.heading, &end.button})
        {
            const Box ink = inkOf(end.canvas, *in);
            CHECK(ink.x >= frame.x);
            CHECK(ink.y >= frame.y);
            CHECK(ink.x + ink.width <= frame.x + frame.width);
            CHECK(ink.y + ink.height <= frame.y + frame.height);
            CHECK(in->place > end.frame.place);
        }
        CHECK(end.button.box == lost.button.box);

        // Its button leaves the fight, and End Turn's place, where it
        // was, now asks nothing and says nothing of leaving
        const Point endTurn = middle(table::END_TURN_BUTTON);
        CHECK(timesIn(end.canvas.textsInside(table::END_TURN_BUTTON),
                      leave) == 0);
        CHECK(clickAt(won, fight, endTurn) == Asked{});
        CHECK(clickAt(won, fight, middle(end.button.box)) ==
              Asked{Asked::Kind::Leave});

        // and a press in the box, but for its button, lands on nothing
        CHECK(clickAt(won, fight, {frame.x + 4, frame.y + 4}) == Asked{});
    }
}

TEST_CASE("From playtest 12, a fight's end box, won or lost, is in the "
          "middle of the screen, over the cave, with the final hand in "
          "sight below it")
{
    const rules::Catalog& catalog = realData().catalog;
    for (const bool inRun : {true, false})
    {
        CAPTURE(inRun);
        const std::string leave = inRun ? "Continue" : "New Fight";
        CardTable won(catalog, leave);
        const rules::Fight wonOne = wonFight(won, inRun);
        CardTable lostOn(catalog, leave);
        const rules::Fight lostOne = lostFight(lostOn, inRun);
        const End ends[] = {endOf(won, wonOne, "You won", leave),
                            endOf(lostOn, lostOne, "You lost", leave)};
        const rules::Fight* fights[] = {&wonOne, &lostOne};
        for (std::size_t one = 0; one < 2; ++one)
        {
            const End& end = ends[one];
            CAPTURE(end.heading.text);

            // Its middle is the screen's, but for a unit's rounding, under
            // the bar along the top
            const Box& frame = end.frame.box;
            CHECK(std::abs(2 * frame.x + frame.width - SCREEN_WIDTH) <= 1);
            CHECK(std::abs(2 * frame.y + frame.height - SCREEN_HEIGHT) <=
                  1);
            CHECK(frame.y > BAR_FOOT);

            // and the hand is below it, every card where it rests and
            // every painting drawn of it, so the final hand stays in sight
            const std::size_t held = fights[one]->view().hand.size();
            for (std::size_t place = 0; place < held; ++place)
            {
                CAPTURE(place);
                CHECK_FALSE(
                    overlap(table::cardBox(place, held, false), frame));
            }
            CHECK(frame.y + frame.height < table::HAND_TOP);
            int paintings = 0;
            for (const Call& call : end.canvas.calls())
            {
                if (call.place < end.veil.place && ofTheHand(call))
                {
                    ++paintings;
                    CAPTURE(call.text);
                    CHECK_FALSE(overlap(call.box, frame));
                }
            }
            CHECK(paintings == static_cast<int>(held));

            // Its button is in it, where a press finds it
            CHECK(overlap(end.button.box, frame));
            CHECK(clickAt(one == 0 ? won : lostOn, *fights[one],
                          middle(table::END_BUTTON)) ==
                  Asked{Asked::Kind::Leave});
        }
    }
}

TEST_CASE("From playtest 11, each fight's end box is as big as its words and "
          "its button need, with even margins all round")
{
    const rules::Catalog& catalog = realData().catalog;
    CardTable won(catalog, "Continue");
    const rules::Fight wonOne = wonFight(won, true);
    const End end = endOf(won, wonOne, "You won", "Continue");
    CardTable lostOn(catalog, "Continue");
    const rules::Fight lostOne = lostFight(lostOn, true);
    const End lost = endOf(lostOn, lostOne, "You lost", "Continue");

    // The margins from the frame to the heading's letters and the button,
    // and between them, are alike, but for a unit's rounding
    for (const End* one : {&end, &lost})
    {
        CAPTURE(one->heading.text);
        const std::vector<int> margins = marginsOf(one->canvas, *one);
        for (const int margin : margins)
        {
            CAPTURE(margin);
            CHECK(margin >= 16);
            CHECK(std::abs(margin - margins[0]) <= 1);
        }
    }

    // and the wider heading makes the wider box, so neither is one size
    // for both
    CHECK(lost.frame.box.width > end.frame.box.width);
}

TEST_CASE("From playtest 11, the caver's health words read whole over the "
          "mark of the damage to come, wherever it ends")
{
    // At every health, the Crawler's bite to come is marked on the caver's
    // bar, with a thin line where it would leave the caver
    const rules::Catalog& catalog = realData().catalog;
    int crossed = 0;
    for (int health = 1; health <= 50; ++health)
    {
        CAPTURE(health);
        rules::Fight fight(catalog,
                           setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
        choose(fight, rules::Choice::setHealth(health, rules::NO_TARGET));
        CardTable on(catalog);
        const RecordingCanvas canvas = drawn(on, fight, START + LATER);
        const std::string said = std::to_string(health) + " / 50 health";

        // The words themselves, in the words' color, drawn last of all
        // those that say them
        std::vector<Call> words;
        std::vector<Call> edges;
        for (const Call& call : canvas.callsWithText(said))
        {
            (call.color == screen::TEXT ? words : edges).push_back(call);
        }
        REQUIRE(words.size() == 1);
        const Call& shown = words[0];
        const Box ink = inkOf(canvas, shown);

        // The mark's line: a thin fill in the words' color across the bar
        Call line;
        for (const Call& call : canvas.callsOf(CallKind::FillBox))
        {
            if (call.color == screen::TEXT && call.box.width <= 3 &&
                call.box.y == shown.box.y &&
                call.box.height == shown.box.height &&
                call.place < shown.place)
            {
                line = call;
            }
        }
        if (line.box.width == 0 || !overlap(line.box, ink))
        {
            continue;
        }

        // Where it crosses the words, they're edged all round, a unit out,
        // in a dark they read on, over the line and under the words, so
        // each letter stands apart from it
        ++crossed;
        for (int dx = -1; dx <= 1; ++dx)
        {
            for (int dy = -1; dy <= 1; ++dy)
            {
                if (dx == 0 && dy == 0)
                {
                    continue;
                }
                CAPTURE(dx);
                CAPTURE(dy);
                const Box at = {shown.box.x + dx, shown.box.y + dy,
                                shown.box.width, shown.box.height};
                bool edged = false;
                for (const Call& edge : edges)
                {
                    edged = edged ||
                            (edge.box == at && edge.place > line.place &&
                             edge.place < shown.place &&
                             edge.size == shown.size &&
                             edge.weight == shown.weight &&
                             edge.align == shown.align &&
                             contrast(edge.color, shown.color) >= 4.5);
                }
                CHECK(edged);
            }
        }
    }

    // The playtest's flaw is among them: the line through "health" or a
    // number, at many a health
    CHECK(crossed >= 10);
}
