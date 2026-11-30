// Our own tests of the reward's screen with the supplies, from Chapter 31,
// beside the contract's in contracts/Chapter31TellTests.cpp: its layout at
// an offer of five Used-up cards, the most an offer holds, with a Pack
// button under each, where nothing overlaps and everything is on the
// screen, above where a save's problem is shown; every Pack button lit as
// the pointer is on it; and the pack's line inside its frame, whatever the
// pack holds.
#include <string>    // std::string, for ids and words
#include <vector>    // std::vector, for packs, offers and calls
#include "doctest/doctest.h"
#include "rules/Run.h"
#include "screen/Palette.h"
#include "screen/run/PlaceScreens.h"
#include "words/Words.h"
#include "../../contracts/Chapter16Helpers.h"
#include "../../contracts/RecordingCanvas.h"

using namespace rules;
using screen::draw::Box;
using screen::draw::Call;
using screen::draw::CallKind;
using screen::draw::Point;
using screen::draw::RecordingCanvas;

namespace
{

// Three more cards marked Used up, Lamp Oil's but for their names, as long
// as the real data's longest, so an offer can hold five that can be packed
const std::vector<std::string> MORE = {"breath", "embrace", "charge"};
const std::vector<std::string> NAMES = {
    "Catch Your Breath+", "Embrace the Dark+", "Blasting Charge+"};

// chapter16Catalog() with those three, which offers only Lamp Oil, Flare
// and them, made once
const Catalog& fiveCatalog()
{
    static const Catalog catalog = []
    {
        Catalog made = chapter16Catalog();
        for (std::size_t one = 0; one < MORE.size(); ++one)
        {
            CardDef card = made.cards.at("lamp_oil");
            card.id = MORE[one];
            card.name = NAMES[one];
            card.mended.clear();
            made.cards[card.id] = card;
        }
        return withOnlyOffered(made, {"lamp_oil", "flare", "breath",
                                      "embrace", "charge"});
    }();
    return catalog;
}

// A run of fiveCatalog() with this pack, which offers five cards after its
// first fight, won, so it's at that offer
Run atOfferOfFive(const std::vector<std::string>& pack)
{
    RunSetup setup = runSetupWith(lineMap());
    setup.tuning.rewardCards = 5;
    setup.pack = pack;
    REQUIRE(checkRunSetup(fiveCatalog(), setup) == "");
    Run run(fiveCatalog(), setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    for (int made = 0; made < 100 && run.state().phase == RunPhase::Fight;
         ++made)
    {
        // The first card that can be played at the husk, which keeps the
        // supplies, or else the turn's end
        Choice choice = Choice::endTurn();
        for (int card = 0; card < 12; ++card)
        {
            if (choice.kind == ChoiceKind::EndTurn &&
                run.canApply(Choice::play(card, 0)))
            {
                choice = Choice::play(card, 0);
            }
        }
        REQUIRE(run.apply(choice));
    }
    REQUIRE(run.state().phase == RunPhase::Reward);
    REQUIRE(run.state().offer.size() == 5);
    return run;
}

// The reward's screen drawn fresh, with the pointer here, if anywhere
RecordingCanvas drawn(const Run& run, const Point* pointer = nullptr)
{
    screen::run::RewardScreen screen(fiveCatalog());
    screen.reset();
    if (pointer != nullptr)
    {
        screen.point(*pointer);
    }
    RecordingCanvas canvas;
    screen.draw(canvas, run);
    return canvas;
}

// Whether two boxes share any unit
bool overlap(const Box& one, const Box& other)
{
    return one.x < other.x + other.width && other.x < one.x + one.width &&
           one.y < other.y + other.height && other.y < one.y + one.height;
}

// Whether a box is wholly inside another
bool inside(const Box& box, const Box& area)
{
    return box.x >= area.x && box.y >= area.y &&
           box.x + box.width <= area.x + area.width &&
           box.y + box.height <= area.y + area.height;
}

// The box of each card offered, as the screen drew it: its leather, the
// smallest filled with it that holds the card's name
std::vector<Box> cardBoxes(const RecordingCanvas& canvas, const Run& run)
{
    std::vector<Box> boxes;
    for (const std::string& id : run.view().offer)
    {
        const std::vector<Call> name =
            canvas.callsWithText(words::cardName(id, fiveCatalog()));
        REQUIRE_FALSE(name.empty());
        Box best;
        for (const Call& fill : canvas.callsOf(CallKind::FillBox))
        {
            if (fill.color == screen::LEATHER &&
                inside(name[0].box, fill.box) &&
                (best.width == 0 || fill.box.width < best.width))
            {
                best = fill.box;
            }
        }
        REQUIRE(best.width > 0);
        boxes.push_back(best);
    }
    return boxes;
}

// The outer edge of the pack's frame, the first rounded box drawn below the
// bar, which drawFrame() draws its frame with
Box frameOf(const RecordingCanvas& canvas)
{
    for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
    {
        if (call.box.y > 200)
        {
            return call.box;
        }
    }
    FAIL("No frame drawn under the cards");
    return Box{};
}

// The top of the strip a save's problem is drawn in, along the screen's foot
int problemTop(const RecordingCanvas& canvas)
{
    return screen::draw::SCREEN_HEIGHT -
           canvas.lineHeight(screen::draw::TextSize::Tiny) - 8;
}

}

TEST_CASE("Five cards offered, each with a Pack button under it, and the "
          "pack's frame, Take None and why, all fit, and nothing overlaps")
{
    const Run run = atOfferOfFive({"charge"});
    const RecordingCanvas canvas = drawn(run);
    const std::vector<Box> cards = cardBoxes(canvas, run);
    const std::vector<Call> packs = canvas.callsWithText(words::PACK);
    REQUIRE(packs.size() == 5);
    const std::vector<Call> skip = canvas.callsWithText("Take None");
    REQUIRE(skip.size() == 1);
    const Box frame = frameOf(canvas);
    const Box screenBox = {0, 0, screen::draw::SCREEN_WIDTH,
                           problemTop(canvas)};

    // Each card and its Pack button, under it and inside its width, on the
    // screen, and no two of them sharing a unit
    std::vector<Box> all = cards;
    for (std::size_t card = 0; card < cards.size(); ++card)
    {
        CAPTURE(card);
        const Box& pack = packs[card].box;
        CHECK(inside(cards[card], screenBox));
        CHECK(pack.y >= cards[card].y + cards[card].height);
        CHECK(pack.x >= cards[card].x);
        CHECK(pack.x + pack.width <= cards[card].x + cards[card].width);
        all.push_back(pack);
    }
    all.push_back(frame);
    all.push_back(skip[0].box);

    // Why taking none can be right, beside Take None, and under the frame
    for (const Call& call : canvas.callsOf(CallKind::Text))
    {
        if (call.color == screen::DIM && call.box.y > frame.y)
        {
            all.push_back(call.box);
        }
    }
    REQUIRE(all.size() > cards.size() * 2 + 2);
    for (std::size_t one = 0; one < all.size(); ++one)
    {
        CAPTURE(one);
        CHECK(inside(all[one], screenBox));
        for (std::size_t other = one + 1; other < all.size(); ++other)
        {
            CAPTURE(other);
            CHECK_FALSE(overlap(all[one], all[other]));
        }
    }
}

TEST_CASE("Every Pack button is lit as the pointer is on it, and asks to "
          "pack its card")
{
    const Run run = atOfferOfFive({});
    const RecordingCanvas fresh = drawn(run);
    const std::vector<Call> packs = fresh.callsWithText(words::PACK);
    REQUIRE(packs.size() == 5);
    for (const Call& pack : packs)
    {
        CHECK(pack.color == screen::TEXT);
    }
    for (std::size_t place = 0; place < packs.size(); ++place)
    {
        CAPTURE(place);
        const Point at = {packs[place].box.x + packs[place].box.width / 2,
                          packs[place].box.y + packs[place].box.height / 2};

        // Pointed at, its word is in the lamp's color, as a lit button's
        // is, and no other's
        const std::vector<Call> lit =
            drawn(run, &at).callsWithText(words::PACK);
        REQUIRE(lit.size() == packs.size());
        for (std::size_t other = 0; other < lit.size(); ++other)
        {
            CHECK((lit[other].color == screen::LIGHT) == (other == place));
        }

        screen::run::RewardScreen screen(fiveCatalog());
        screen.reset();
        screen.press(at, run);
        CHECK(screen.release(at, run) ==
              screen::run::Asked{screen::run::Asked::Kind::Choose,
                                 Choice::packCard(static_cast<int>(place))});
    }
}

TEST_CASE("The pack's line stays inside its frame, whatever the pack holds")
{
    for (const std::vector<std::string>& pack :
         std::vector<std::vector<std::string>>{
             {}, {"breath"}, {"breath", "embrace"}, {"charge", "breath"}})
    {
        CAPTURE(pack.size());
        const Run run = atOfferOfFive(pack);
        const RecordingCanvas canvas = drawn(run);
        const Box frame = frameOf(canvas);
        const std::string line =
            words::packWords(run.view(), fiveCatalog()) + " " +
            words::packingWords();
        std::string found;
        for (const Call& call : canvas.callsOf(CallKind::Text))
        {
            if (call.color == screen::TEXT && overlap(call.box, frame))
            {
                CHECK(inside(call.box, Box{frame.x + 8, frame.y + 8,
                                           frame.width - 16,
                                           frame.height - 16}));
                found += (found.empty() ? "" : " ") + call.text;
            }
        }
        CHECK(found == line);
    }
}
