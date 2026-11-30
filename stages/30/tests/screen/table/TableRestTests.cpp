// Our own tests of the rest of the card table's look, from the look
// survey's Job 6: each card's name banner in its kind's color, the piles as
// stacks of card backs with large counts, the first turn's help, the line
// beside the target a card is aimed at, Undo hidden in a run, the health
// bars red with their words readable, and a risen card clear of them
#include <algorithm>   // std::count, std::max and std::min, for texts
#include <cmath>       // std::pow, for a color's brightness
#include <cstddef>     // std::size_t, for counts and places
#include <string>      // std::string, for texts and ids
#include <tuple>       // std::tuple, for each pile's place, name and count
#include <vector>      // std::vector, for decks, calls and texts
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/CardTable.h"
#include "screen/table/Cards.h"
#include "screen/Palette.h"
#include "screen/table/TableLayout.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

using namespace screen::draw;
using screen::table::CardTable;
using Asked = CardTable::Asked;
namespace table = screen::table;

namespace
{

// A hand of two Pick Swings and three Braces, in that order
const std::vector<std::string> SWINGS_AND_BRACES = {
    "pick_swing", "pick_swing", "brace", "brace", "brace"};

// A time for the tests to start at
constexpr table::Ms START = 1000;

// What the first turn's help says
const std::string PLAY_HELP =
    "Click a card to pick it up, or drag it to play it.";
const std::string NEXT_HELP =
    "Over each enemy is the move it makes when you end your turn.";

// How many times this text was drawn, among these
int timesIn(const std::vector<std::string>& texts, const std::string& text)
{
    return static_cast<int>(std::count(texts.begin(), texts.end(), text));
}

// The middle of a box
Point middle(const Box& box)
{
    return {box.x + box.width / 2, box.y + box.height / 2};
}

// Whether two boxes share any unit
bool overlap(const Box& a, const Box& b)
{
    return a.x < b.x + b.width && b.x < a.x + a.width &&
           a.y < b.y + b.height && b.y < a.y + a.height;
}

// A click at the middle of this box, at this time
Asked clickIn(CardTable& on, const Box& box, const rules::Fight& fight,
              table::Ms now = START)
{
    on.press(middle(box), fight, now);
    return on.release(middle(box), fight, now);
}

// The table drawn at this time, on a recording canvas
RecordingCanvas drawn(CardTable& on, const rules::Fight& fight,
                      table::Ms now = START)
{
    RecordingCanvas canvas;
    on.draw(canvas, fight, "", now);
    return canvas;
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

// The box a line of text drawn by this call covers, as the recording
// canvas measures it, placed in its box as its Align says
Box inkOf(const RecordingCanvas& canvas, const Call& call)
{
    const int wide = canvas.lineWidth(call.text, call.size, call.weight);
    int x = call.box.x;
    if (call.align == Align::Center)
    {
        x += (call.box.width - wide) / 2;
    }
    else if (call.align == Align::Right)
    {
        x += call.box.width - wide;
    }
    const int tall = canvas.lineHeight(call.size);
    return {x, call.box.y + (call.box.height - tall) / 2, wide, tall};
}

// The filled boxes and rounded boxes drawn under a call, before it, that
// share a unit with what it covers
std::vector<Call> fillsUnder(const RecordingCanvas& canvas, const Call& over,
                             const Box& covered)
{
    std::vector<Call> under;
    for (const Call& call : canvas.calls())
    {
        if (call.place < over.place &&
            (call.kind == CallKind::FillBox ||
             call.kind == CallKind::RoundedBox) &&
            call.color.a > 0 && overlap(call.box, covered))
        {
            under.push_back(call);
        }
    }
    return under;
}

// Whether a line of text was drawn on a plate of its own: a fill, drawn
// just before it, that holds all of it
bool onAPlate(const RecordingCanvas& canvas, const Call& text)
{
    const Box ink = inkOf(canvas, text);
    for (const Call& call : fillsUnder(canvas, text, ink))
    {
        if (call.box.x <= ink.x && call.box.y <= ink.y &&
            call.box.x + call.box.width >= ink.x + ink.width &&
            call.box.y + call.box.height >= ink.y + ink.height &&
            call.color.a >= 150)
        {
            return true;
        }
    }
    return false;
}

}

TEST_CASE("From the look survey, each card's name banner is in its kind's "
          "color, so an attack, a skill and Gear are told apart at a glance")
{
    const rules::Catalog& catalog = realData().catalog;
    const Box box = table::cardBox(0, 5, false);

    // The fill under a card's name, drawn last before its first line, whose
    // words read on it
    const auto bannerOf = [&](const std::string& id)
    {
        const rules::CardDef* def = catalog.findCard(id);
        REQUIRE(def != nullptr);
        RecordingCanvas canvas;
        table::drawCard(canvas, box, rules::Card{id, 0}, catalog, true,
                        false);
        const Call* name = nullptr;
        for (const Call& call : canvas.callsOf(CallKind::Text))
        {
            if (name == nullptr && call.weight == Weight::SemiBold &&
                call.text.size() > 2 && def->name.rfind(call.text, 0) == 0)
            {
                name = &canvas.calls()[call.place];
            }
        }
        REQUIRE(name != nullptr);
        const std::vector<Call> under =
            fillsUnder(canvas, *name, inkOf(canvas, *name));
        REQUIRE_FALSE(under.empty());
        const Color banner = under.back().color;
        CHECK(banner.a == 255);
        CHECK(contrast(banner, name->color) >= 4.5);
        return banner;
    };
    const Color attack = bannerOf("pick_swing");
    const Color skill = bannerOf("brace");
    const Color gear = bannerOf("belay_rig");
    CHECK(attack != skill);
    CHECK(attack != gear);
    CHECK(skill != gear);

    // An attack's is a red, as damage is, and a skill's a blue
    CHECK(attack.r > 2 * attack.b);
    CHECK(skill.b > skill.r);

    // and every card of a kind, mended ones among them, has its kind's
    for (const auto& [id, def] : catalog.cards)
    {
        CAPTURE(id);
        const Color expected =
            def.kind == rules::CardKind::Attack
                ? attack
                : (def.kind == rules::CardKind::Skill ? skill : gear);
        CHECK(bannerOf(id) == expected);
    }
}

TEST_CASE("From the look survey, the piles are stacks of card backs, each "
          "with its name and the book's large count")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(starterDeck(), {"pale_crawler"}));
    REQUIRE(fight.view().drawPile.size() == 5);
    REQUIRE(fight.view().discardPile.empty());
    CardTable on(catalog);
    const RecordingCanvas canvas = drawn(on, fight);

    // The backs of a pile: rounded boxes, filled and edged in brass, each
    // inside its place, so a click on any of it opens it
    const auto backsIn = [&canvas](const Box& pile)
    {
        int backs = 0;
        for (const Call& call : canvas.callsInside(pile))
        {
            if (call.kind == CallKind::RoundedBox && call.color.a == 255 &&
                call.thickness > 0)
            {
                ++backs;
                CHECK(call.radius > 0);
            }
        }
        return backs;
    };
    CHECK(backsIn(table::DRAW_PILE) == 3);
    CHECK(backsIn(table::DISCARD_PILE) == 0);

    // Each with its name, and its count in Huge text, on a plate over its
    // top back, as large as the book's
    for (const auto& [pile, name, count] :
         {std::tuple{table::DRAW_PILE, "Draw", "5"},
          std::tuple{table::DISCARD_PILE, "Discard", "0"}})
    {
        CAPTURE(name);
        CHECK(timesIn(canvas.textsInside(pile), name) == 1);
        const std::vector<Call> counted = canvas.callsWithText(count);
        int found = 0;
        for (const Call& call : counted)
        {
            if (overlap(call.box, pile) && call.size == TextSize::Huge)
            {
                ++found;
                CHECK(onAPlate(canvas, call));
            }
        }
        CHECK(found == 1);
    }

    // An empty pile is an empty slot: its edge alone
    bool slot = false;
    for (const Call& call : canvas.callsInside(table::DISCARD_PILE))
    {
        slot = slot || (call.kind == CallKind::RoundedBox &&
                         call.color.a == 0 && call.thickness > 0);
    }
    CHECK(slot);
}

TEST_CASE("From the look survey, on a fight's first turn two help lines say "
          "how to play a card and what's over each enemy, clear of them all")
{
    const rules::Catalog& catalog = realData().catalog;
    const std::vector<std::vector<std::string>> fights = {
        {"pale_crawler"},
        {"swarm_mother"},
        {"unlit"},
        {"swarm_mother", "drip_bat", "drip_bat", "drip_bat", "drip_bat"}};
    for (const std::vector<std::string>& foes : fights)
    {
        for (const bool practice : {true, false})
        {
            CAPTURE(foes.front());
            CAPTURE(practice);
            rules::FightSetup setup = setupWith(SWINGS_AND_BRACES, foes);
            setup.takeBacks = practice;
            rules::Fight fight(catalog, setup);
            CardTable on(catalog, practice ? "New Fight" : "Continue");
            RecordingCanvas canvas = drawn(on, fight);

            // In a run, where the Unlit is met, both lines show; in
            // practice, under Undo's reason, those that fit clear of every
            // enemy do, which is both but for the Unlit, the tallest
            const std::vector<Call> play = canvas.callsWithText(PLAY_HELP);
            const std::vector<Call> next = canvas.callsWithText(NEXT_HELP);
            CHECK(play.size() == 1);
            if (!practice || foes.front() != "unlit")
            {
                CHECK(next.size() == 1);
            }

            // Each on a plate, clear of every name and next move on the
            // table, a next move's plate reaching a little over its caption,
            // and of Undo's reason
            std::vector<Box> creatures;
            for (const Call& call : canvas.callsWithText("Next move"))
            {
                const Box caption = inkOf(canvas, call);
                creatures.push_back({caption.x, caption.y - 6, caption.width,
                                     caption.height + 6});
            }
            CHECK(creatures.size() == foes.size());
            for (std::size_t place = 0; place < foes.size(); ++place)
            {
                creatures.push_back(table::enemyParts(foes, place).name);
            }
            for (const std::vector<Call>* lines : {&play, &next})
            {
                for (const Call& line : *lines)
                {
                    CHECK(onAPlate(canvas, line));
                    const Box ink = inkOf(canvas, line);
                    CHECK(ink.y >= 52);
                    for (const Box& creature : creatures)
                    {
                        CHECK_FALSE(overlap(ink, creature));
                    }
                    for (const Call& reason : canvas.callsWithText(
                             fight.takeBackRefusal().text))
                    {
                        CHECK_FALSE(overlap(ink, inkOf(canvas, reason)));
                    }
                }
            }

            // Not once the turn ends, as the enemies make their moves
            choose(fight, rules::Choice::endTurn());
            REQUIRE(fight.view().turn == 2);
            CardTable later(catalog);
            canvas = drawn(later, fight);
            CHECK(timesIn(canvas.texts(), PLAY_HELP) == 0);
            CHECK(timesIn(canvas.texts(), NEXT_HELP) == 0);
        }
    }
}

TEST_CASE("From the look survey, while a card is aimed at an enemy, a line "
          "beside the lit target says what the card will do to whom")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    const std::string said = "Pick Swing at the Pale Crawler: Deal 5 damage";
    CardTable on(catalog);
    CHECK(drawn(on, fight).callsWithText(said).empty());

    // Picked up, it says nothing until it's aimed, and the first turn's
    // help steps aside for it
    REQUIRE(clickIn(on, table::cardBox(0, 5, false), fight) == Asked{});
    RecordingCanvas canvas = drawn(on, fight, START + 10);
    CHECK(canvas.callsWithText(said).empty());
    CHECK(timesIn(canvas.texts(), PLAY_HELP) == 0);
    CHECK(timesIn(canvas.texts(), NEXT_HELP) == 0);

    // Aimed at the Crawler, it says it, on a plate, in the Crawler's
    // column, over its next move, clear of its name and of the bar
    const table::EnemyParts crawler = table::enemyParts({"pale_crawler"}, 0);
    on.point(middle(crawler.figure), fight, START + 20);
    canvas = drawn(on, fight, START + 30);
    const std::vector<Call> line = canvas.callsWithText(said);
    REQUIRE(line.size() == 1);
    CHECK(onAPlate(canvas, line[0]));
    const std::vector<Call> caption = canvas.callsWithText("Next move");
    REQUIRE(caption.size() == 1);
    const Box ink = inkOf(canvas, line[0]);
    CHECK(ink.y >= 52);
    CHECK(ink.y + ink.height <= caption[0].box.y - 4);
    CHECK(ink.x <= middle(crawler.box).x);
    CHECK(ink.x + ink.width >= middle(crawler.box).x);
    CHECK(ink.x >= 0);
    CHECK(ink.x + ink.width <= SCREEN_WIDTH);
    CHECK_FALSE(overlap(ink, crawler.name));

    // and pointed away, it's gone
    on.point({300, 200}, fight, START + 40);
    CHECK(drawn(on, fight, START + 50).callsWithText(said).empty());
}

TEST_CASE("From the look survey, Undo is hidden in a run, as the owner "
          "decided, and in practice it stays, with its reason under the bar")
{
    const rules::Catalog& catalog = realData().catalog;

    // In a run every play stands, so there's no Undo, nor its reason, and a
    // click where it was, or Ctrl+Z, asks nothing
    rules::FightSetup setup = setupWith(SWINGS_AND_BRACES, {"pale_crawler"});
    setup.takeBacks = false;
    rules::Fight run(catalog, setup);
    choose(run, rules::Choice::play(2, rules::NO_TARGET));
    CardTable inRun(catalog, "Continue");
    RecordingCanvas canvas = drawn(inRun, run);
    CHECK(canvas.callsWithText("Undo").empty());
    CHECK(canvas.callsWithText(run.takeBackRefusal().text).empty());
    CHECK(canvas.callsInside(table::UNDO_BUTTON).empty());
    CHECK(clickIn(inRun, table::UNDO_BUTTON, run) == Asked{});
    CHECK(inRun.takeBack(run, START) == Asked{});

    // In practice it's there, greyed out while it can't be used, its reason
    // in the middle of its place under the bar, on a plate
    rules::Fight practice(catalog,
                          setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    CardTable table(catalog);
    canvas = drawn(table, practice);
    CHECK(canvas.callsWithText("Undo").size() == 1);
    const std::vector<Call> reason =
        canvas.callsWithText("Nothing has been played this turn.");
    REQUIRE(reason.size() == 1);
    CHECK(reason[0].align == Align::Center);
    CHECK(reason[0].box == table::UNDO_REASON);
    CHECK(onAPlate(canvas, reason[0]));
    choose(practice, rules::Choice::play(2, rules::NO_TARGET));
    CHECK(clickIn(table, table::UNDO_BUTTON, practice, START + 10) ==
          Asked{Asked::Kind::TakeBack});
}

TEST_CASE("From the look survey, the health bars are red, as the first "
          "build's are, and their words read on every part of them")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    choose(fight, rules::Choice::setHealth(30, rules::NO_TARGET));
    choose(fight, rules::Choice::setHealth(12, 0));
    CardTable on(catalog);
    const RecordingCanvas canvas = drawn(on, fight, START + 600000);

    // The caver's, whose bite to come is marked on it, and the Crawler's
    for (const std::string words : {"30 / 50 health", "12 / 24 health"})
    {
        CAPTURE(words);

        // The words themselves, drawn last, from playtest 11 over the dark
        // edge the caver's have where the mark's line crosses them
        const std::vector<Call> said = canvas.callsWithText(words);
        REQUIRE_FALSE(said.empty());
        const Call& shown = said.back();
        const Box bar = shown.box;

        // Its health is red: the fill from its left end
        bool red = false;
        for (const Call& call : fillsUnder(canvas, shown, bar))
        {
            if (call.box.x == bar.x && call.box.y == bar.y &&
                call.box.width < bar.width && call.box.width > 0)
            {
                red = call.color.r > 2 * call.color.g &&
                      call.color.r > 2 * call.color.b;
            }
        }
        CHECK(red);

        // and its words read on every fill under them, but the mark's thin
        // line, where the attacks shown would leave the caver, against which
        // they're edged, as EndBoxTests.cpp checks
        const Box ink = inkOf(canvas, shown);
        for (const Call& call : fillsUnder(canvas, shown, ink))
        {
            if (call.box.width > 3)
            {
                CAPTURE(call.box.x);
                CHECK(contrast(call.color, shown.color) >= 4.5);
            }
        }
    }
}

TEST_CASE("From the look survey, a risen or picked-up card rises less, so it "
          "never hides a health bar on the floor")
{
    const int barFoot = table::FLOOR + table::BAR_DOWN + table::BAR_HEIGHT;
    for (std::size_t count = 1; count <= 10; ++count)
    {
        for (std::size_t place = 0; place < count; ++place)
        {
            CAPTURE(count);
            CAPTURE(place);
            const Box risen = table::cardBox(place, count, true);
            CHECK(risen.y >= barFoot + 2);
            CHECK(risen.y < table::HAND_TOP);
            CHECK(risen.y + risen.height <= SCREEN_HEIGHT);
        }
    }
}
