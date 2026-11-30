// Our own tests of a mend's card face, from John's seventh and eighth
// playtests, drawn on the recording canvas: each card is drawn as the hand
// draws it, and what it becomes beside it, the same way, every line inside
// its card, and the deck a discovery's mend is taken with shows them as
// the camp's does
#include <cstddef>   // std::size_t, for places among the calls
#include <string>    // std::string, for texts
#include <vector>    // std::vector, for calls and options
#include "doctest/doctest.h"
#include "rules/Run.h"
#include "screen/Palette.h"
#include "screen/run/PlaceScreens.h"
#include "screen/table/Cards.h"
#include "../../contracts/Chapter16Helpers.h"
#include "../../contracts/DataHelpers.h"
#include "../../contracts/RecordingCanvas.h"

using namespace rules;
using namespace screen::run;
using screen::draw::Box;
using screen::draw::Call;
using screen::draw::CallKind;
using screen::draw::Point;
using screen::draw::RecordingCanvas;

namespace
{

// A pair on the deck picker's page of pairs, the size it draws each one
// at, from playtest 8: room for a card and what it becomes, side by side,
// each as wide as the left half and the right half leave
const Box PAIR = {100, 100, 290, 152};
const Box LEFT_CARD = {100, 100, 140, 152};
const Box RIGHT_CARD = {250, 100, 140, 152};

// Every text the screen drew, one after another, with a space between, so
// a text wrapped over lines reads as it's written
std::string drawnText(const RecordingCanvas& canvas)
{
    std::string all;
    for (const std::string& text : canvas.texts())
    {
        all += text + " ";
    }
    return all;
}

// The calls the hand's way of drawing a card makes for this card in this
// box, as one that can be played or not, and lifted or not
std::vector<Call> handDraws(const Catalog& catalog, const std::string& id,
                            const Box& box, bool playable, bool lifted)
{
    RecordingCanvas canvas;
    screen::table::drawCard(canvas, box, Card{id, -1}, catalog, playable,
                            lifted);
    return canvas.calls();
}

// Whether these calls hold those, one after another with nothing between,
// whatever their places among the calls, from the first at or after this
// place. Returns the place after them, or 0 if they aren't there
std::size_t holds(const std::vector<Call>& calls,
                  const std::vector<Call>& wanted, std::size_t from)
{
    const auto same = [](Call a, Call b)
    {
        a.place = 0;
        b.place = 0;
        return a == b;
    };
    for (std::size_t start = from; start + wanted.size() <= calls.size();
         ++start)
    {
        std::size_t matched = 0;
        while (matched < wanted.size() &&
               same(calls[start + matched], wanted[matched]))
        {
            ++matched;
        }
        if (matched == wanted.size())
        {
            return start + matched;
        }
    }
    return 0;
}

// The boxes the face below was handed, in order
std::vector<Box> handed;

// A deck picker's card face that draws nothing, and notes the box it was
// handed in handed
void boxFace(screen::draw::Canvas&, const Catalog&, const std::string&,
             const Box& box, bool, bool)
{
    handed.push_back(box);
}

// The choice of mending the card at this place in the deck, for a picker
Choice mendOf(int card, int)
{
    return Choice::mend(card);
}

}

TEST_CASE("A page of pairs holds twelve, each with room for a card and what "
          "it becomes, above Back")
{
    // From playtest 8, the camp's deck, and a discovery's to mend from, is
    // laid out in pairs, as big as a mend's face is drawn at, so a deck of
    // 13 shows 12, and then the 13th on the next page
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Camp}));
    setup.deck = std::vector<std::string>(13, "brace");
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    DeckPicker picker;
    picker.open("Mend which card?", mendOf, 0, boxFace, PickerPage::Pairs);
    handed.clear();
    RecordingCanvas first;
    picker.draw(first, run, catalog, -1);
    REQUIRE(handed.size() == 12);
    CHECK(DeckPicker::PAIRS_A_PAGE == 12);
    const std::vector<Call> back = first.callsWithText("Back");
    REQUIRE_FALSE(back.empty());
    for (std::size_t one = 0; one < handed.size(); ++one)
    {
        const Box& box = handed[one];
        CAPTURE(one);
        CHECK(box.width == PAIR.width);
        CHECK(box.height == PAIR.height);
        CHECK(box.x >= 0);
        CHECK(box.x + box.width <= screen::draw::SCREEN_WIDTH);
        CHECK(box.y + box.height < back[0].box.y);
        for (std::size_t other = 0; other < one; ++other)
        {
            const Box& them = handed[other];
            CHECK((box.x >= them.x + them.width ||
                   them.x >= box.x + box.width ||
                   box.y >= them.y + them.height ||
                   them.y >= box.y + box.height));
        }
    }

    // and a picker of plain cards shows all 13 on its first page, as it
    // holds 28
    picker.open("Choose the card", mendOf, 0, boxFace);
    handed.clear();
    RecordingCanvas plain;
    picker.draw(plain, run, catalog, -1);
    CHECK(handed.size() == 13);
}

TEST_CASE("A mend's card face draws the card and what it becomes as the "
          "hand draws them, side by side")
{
    // From playtest 8, every card that can be mended, and its mended form
    // beside it, each with its painting, cost, name and text, lifted when
    // the pair is pressed
    const Catalog& catalog = realData().catalog;
    int mendable = 0;
    for (const auto& [id, def] : catalog.cards)
    {
        if (def.mended.empty())
        {
            continue;
        }
        ++mendable;
        CAPTURE(id);
        for (const bool pressed : {false, true})
        {
            RecordingCanvas canvas;
            mendFace(canvas, catalog, id, PAIR, true, pressed);
            const std::size_t after =
                holds(canvas.calls(),
                      handDraws(catalog, id, LEFT_CARD, true, pressed), 0);
            CHECK(after > 0);
            CHECK(holds(canvas.calls(),
                        handDraws(catalog, def.mended, RIGHT_CARD, true,
                                  pressed),
                        after) > 0);
            CHECK(canvas.callsOf(CallKind::Picture).size() == 2);
        }
    }
    CHECK(mendable > 0);
}

TEST_CASE("A card that can't be mended is drawn alone, as the hand draws "
          "one it can't play, veiled, and says why")
{
    const Catalog& catalog = realData().catalog;
    RecordingCanvas canvas;
    mendFace(canvas, catalog, "pick_swing_mended", PAIR, false, false);
    CHECK(holds(canvas.calls(),
                handDraws(catalog, "pick_swing_mended", LEFT_CARD, false,
                          false),
                0) > 0);
    CHECK(canvas.callsOf(CallKind::Picture).size() == 1);
    bool veiled = false;
    for (const Call& call : canvas.callsOf(CallKind::FillBox))
    {
        veiled = veiled || (call.box == LEFT_CARD && call.color.a < 255 &&
                            call.color.r == 0);
    }
    CHECK(veiled);
    CHECK(canvas.callsWithText("Can't be mended").size() == 1);
    CHECK(canvas.textsInside(RIGHT_CARD) ==
          std::vector<std::string>{"Can't be mended"});
}

TEST_CASE("A discovery's mend shows each card and its mended form, as the "
          "camp's does")
{
    const Catalog catalog =
        withOnlyDiscovery(chapter16Catalog(), "still_water");
    Run run(catalog, runSetupWith(lineMap({PlaceKind::Discovery})));
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    DiscoveryScreen screen(catalog);
    screen.reset();
    const std::vector<OptionDef>& options =
        catalog.discoveries.at("still_water").options;
    RecordingCanvas closed;
    screen.draw(closed, run);
    const std::vector<screen::draw::Call> mend =
        closed.callsWithText(options[0].text);
    REQUIRE_FALSE(mend.empty());
    const Box box = mend[0].box;
    const Point middle = {box.x + box.width / 2, box.y + box.height / 2};
    screen.press(middle, run);
    CHECK(screen.release(middle, run) == Asked{});

    // Each Brace has a Firm Brace beside it, which gains 7 Guard
    RecordingCanvas open;
    screen.draw(open, run);
    const CardDef* firm = catalog.findCard("firm_brace");
    REQUIRE(firm != nullptr);
    CHECK(open.callsWithText("Firm Brace").size() == 4);
    CHECK(open.callsOfPicture("cards/brace").size() == 8);
    CHECK(drawnText(open).find(firm->text) != std::string::npos);
}

TEST_CASE("Every line of a mend's card face stays inside its card, the "
          "longest mended names among them")
{
    const Catalog& catalog = realData().catalog;
    int mendable = 0;
    for (const auto& [id, def] : catalog.cards)
    {
        if (def.mended.empty())
        {
            continue;
        }
        ++mendable;
        CAPTURE(id);
        RecordingCanvas canvas;
        mendFace(canvas, catalog, id, PAIR, true, false);
        for (const Call& call : canvas.callsOf(CallKind::Text))
        {
            CAPTURE(call.text);
            CHECK(canvas.lineWidth(call.text, call.size, call.weight) <=
                  call.box.width);
            const auto inside = [&call](const Box& card)
            {
                return call.box.x >= card.x &&
                       call.box.x + call.box.width <= card.x + card.width &&
                       call.box.y >= card.y &&
                       call.box.y + call.box.height <= card.y + card.height;
            };
            CHECK((inside(LEFT_CARD) || inside(RIGHT_CARD)));
        }

        // and it still says what the card becomes, its name and text whole
        const CardDef* mended = catalog.findCard(def.mended);
        REQUIRE(mended != nullptr);
        CHECK(drawnText(canvas).find(mended->name) != std::string::npos);
        CHECK(drawnText(canvas).find(mended->text) != std::string::npos);
    }
    CHECK(mendable > 0);
    for (const char* longest :
         {"blasting_charge", "polish_the_glass", "trim_the_wick"})
    {
        CAPTURE(longest);
        REQUIRE(catalog.findCard(longest) != nullptr);
        CHECK_FALSE(catalog.findCard(longest)->mended.empty());
    }
}
