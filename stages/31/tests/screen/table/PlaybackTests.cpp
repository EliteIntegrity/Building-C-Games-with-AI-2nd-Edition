// Our own tests of how the card table plays out a choice's events: one at
// a time, in order, at the times in screen/table/Timings.h, so numbers
// change as their beats come, the lamp flickers to its new Light, enemies
// arrive and fall, and once it's done, every number is the View's
#include <algorithm>   // std::max and std::count, for times and texts
#include <cstddef>     // std::size_t, for places
#include <string>      // std::string, for texts and ids
#include <vector>      // std::vector, for decks, calls and events
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/CardTable.h"
#include "screen/table/TableLayout.h"
#include "screen/table/Timings.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

using namespace screen::draw;
using screen::table::CardTable;
namespace table = screen::table;

// A hand of two Pick Swings and three Braces, in that order
static const std::vector<std::string> SWINGS_AND_BRACES = {
    "pick_swing", "pick_swing", "brace", "brace", "brace"};

// A time for the tests to start at
constexpr table::Ms START = 1000;

// Long enough for any choice to be played out
constexpr table::Ms LATER = 600000;

// How many times this text was drawn, among these
static int timesIn(const std::vector<std::string>& texts,
                   const std::string& text)
{
    return static_cast<int>(std::count(texts.begin(), texts.end(), text));
}

// The table drawn at this time, on a recording canvas
static RecordingCanvas drawn(CardTable& on, const rules::Fight& fight,
                             table::Ms now)
{
    RecordingCanvas canvas;
    on.draw(canvas, fight, "", now);
    return canvas;
}

// The Light the screen was lit by in a frame
static int litBy(const RecordingCanvas& canvas)
{
    const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
    REQUIRE(lights.size() == 1);
    return lights[0].light;
}

// When the beat of the first event of this kind after these many events
// starts, if the table starts playing them out at START
static table::Ms beatOf(const rules::Fight& fight, std::size_t from,
                        rules::EventKind kind)
{
    table::Ms at = START;
    const std::vector<rules::Event>& events = fight.events();
    for (std::size_t place = from; place < events.size(); ++place)
    {
        if (events[place].kind == kind)
        {
            return at;
        }
        at += table::timingOf(events[place].kind).gap;
    }
    FAIL("no such event");
    return at;
}

TEST_CASE("A card played is played out in order, each number changing as "
          "its beat comes")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"drip_bat", "drip_bat"}));
    CardTable on(catalog);
    on.update(fight, 0);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::play(0, 0));
    on.update(fight, START);
    CHECK(on.playing());

    // The card flies first, before the hit lands
    const Box left = table::enemyBoxes(2)[0];
    RecordingCanvas canvas = drawn(on, fight, START + 1);
    CHECK(timesIn(canvas.textsInside(left), "10 / 10 health") == 1);
    CHECK(timesIn(canvas.texts(), "Stamina 3") == 1);

    const table::Ms hit = beatOf(fight, before, rules::EventKind::Damaged);
    CHECK(hit > START);
    canvas = drawn(on, fight, hit);
    CHECK(timesIn(canvas.textsInside(left), "5 / 10 health") == 1);
    CHECK(timesIn(canvas.texts(), "Stamina 2") == 1);
    CHECK(timesIn(canvas.texts(), "-5") == 1);

    // and once it's all played out, every number is the View's
    canvas = drawn(on, fight, START + LATER);
    CHECK_FALSE(on.playing());
    CHECK(on.differences().empty());
    CHECK(timesIn(canvas.texts(), "-5") == 0);
}

TEST_CASE("A press while a choice is played out finishes it at once, and "
          "on a button, presses it too")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    CardTable on(catalog);
    on.update(fight, 0);
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START);
    REQUIRE(on.playing());

    // A press on a card only finishes it, since the hand has moved
    const Point card = {table::cardBox(0, 5, false).x + 10,
                        table::cardBox(0, 5, false).y + 10};
    on.press(card, fight, START + 5);
    CHECK_FALSE(on.playing());
    CHECK(on.differences().empty());
    CHECK(on.release(card, fight, START + 6) == CardTable::Asked{});
    const RecordingCanvas canvas = drawn(on, fight, START + 7);
    CHECK(timesIn(canvas.texts(), "Turn 2") == 1);

    // A press on End Turn finishes it, and ends the turn
    choose(fight, rules::Choice::play(0, 0));
    on.update(fight, START + 10);
    REQUIRE(on.playing());
    const Point end = {table::END_TURN_BUTTON.x + 10,
                       table::END_TURN_BUTTON.y + 10};
    on.press(end, fight, START + 11);
    CHECK_FALSE(on.playing());
    CHECK(on.release(end, fight, START + 12) ==
          CardTable::Asked{CardTable::Asked::Kind::Choose,
                           rules::Choice::endTurn()});
}

TEST_CASE("From playtest 4, the hand answers at once: a card can be picked "
          "up and played the moment the last one's played, while it plays "
          "out")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"drip_bat", "drip_bat"}));
    CardTable on(catalog);
    on.update(fight, 0);
    choose(fight, rules::Choice::play(0, 0));
    on.update(fight, START);
    REQUIRE(on.playing());

    // A quick drag of the next Pick Swing catches it, and the playing out
    // runs on as it's dragged to the right Drip Bat, which asks for it
    const Box swing = table::cardBox(0, 4, false);
    const Point from = {swing.x + 20, swing.y + 20};
    on.press(from, fight, START + 40);
    CHECK(on.playing());
    const Box right = table::enemyBoxes(2)[1];
    const Point to = {right.x + right.width / 2, right.y + right.height / 2};
    on.point({from.x + 30, from.y - 30}, fight, START + 50);
    on.point(to, fight, START + 60);
    CHECK(on.playing());
    const RecordingCanvas canvas = drawn(on, fight, START + 70);
    CHECK(timesIn(canvas.textsInside(table::centeredAt(
                      to, table::CARD_WIDTH, table::CARD_HEIGHT)),
                  "Pick Swing") == 1);
    CHECK(on.release(to, fight, START + 80) ==
          CardTable::Asked{CardTable::Asked::Kind::Choose,
                           rules::Choice::play(0, 1)});

    // and a click picks one up too, and a second plays it, while it plays
    // out
    choose(fight, rules::Choice::play(0, 1));
    on.update(fight, START + 90);
    REQUIRE(on.playing());
    const Box brace = table::cardBox(0, 3, false);
    const Point middle = {brace.x + 20, brace.y + 20};
    on.press(middle, fight, START + 100);
    CHECK(on.release(middle, fight, START + 110) == CardTable::Asked{});
    CHECK(on.playing());
    const Point above = {700, 460};
    on.press(above, fight, START + 120);
    CHECK(on.release(above, fight, START + 130) ==
          CardTable::Asked{CardTable::Asked::Kind::Choose,
                           rules::Choice::play(0, rules::NO_TARGET)});
}

TEST_CASE("The lamp flickers to its new Light as its beat comes, and the "
          "screen is lit by the Light shown")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    CardTable on(catalog);
    on.update(fight, 0);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START);
    const table::Ms change =
        beatOf(fight, before, rules::EventKind::LightChanged);

    CHECK(litBy(drawn(on, fight, change - 1)) == 6);
    CHECK(litBy(drawn(on, fight, change)) == 5);
    CHECK(litBy(drawn(on, fight, change + table::FLICKER)) == 6);
    CHECK(litBy(drawn(on, fight, change + 2 * table::FLICKER)) == 5);
    CHECK(litBy(drawn(on, fight, START + LATER)) == 5);
}

TEST_CASE("Once the Light falls into the Dark as its beat comes, the enemy "
          "panel hides what the Dark hides, while it plays out")
{
    // From Chapter 22's review: Douse, played in the Bright, sets the Light
    // to 0, and the Pale Crawler's attack, shown in full before it, mustn't
    // show its name or number in the Dark that follows, even before the
    // playing out is done
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith({"douse", "brace", "brace", "brace",
                                  "brace"},
                                 {"pale_crawler"}));
    REQUIRE(fight.view().enemies[0].intention.amount.has_value());
    CardTable on(catalog);
    on.update(fight, 0);
    const Box crawler = table::enemyBoxes(1)[0];
    const std::vector<std::string> bright =
        drawn(on, fight, 0).textsInside(crawler);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::play(0, rules::NO_TARGET));
    on.update(fight, START);
    const table::Ms dark =
        beatOf(fight, before, rules::EventKind::LightChanged);
    const std::vector<std::string> during =
        drawn(on, fight, dark).textsInside(crawler);
    CHECK(on.playing());
    const std::vector<std::string> settled =
        drawn(on, fight, START + LATER).textsInside(crawler);
    CHECK_FALSE(on.playing());

    // What the Bright showed that the Dark doesn't, which is the attack's
    // name and number, is gone as soon as the Light is
    std::vector<std::string> hidden;
    for (const std::string& text : bright)
    {
        if (timesIn(settled, text) == 0)
        {
            hidden.push_back(text);
        }
    }
    REQUIRE_FALSE(hidden.empty());
    for (const std::string& text : hidden)
    {
        CHECK_MESSAGE(timesIn(during, text) == 0,
                      "\"", text, "\" still shows in the Dark");
    }
}

TEST_CASE("An enemy that dies falls, and then leaves the table to the "
          "living")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"drip_bat", "drip_bat"}));
    choose(fight, rules::Choice::setHealth(1, 0));
    CardTable on(catalog);
    on.update(fight, 0);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::play(0, 0));
    on.update(fight, START);
    const table::Ms died = beatOf(fight, before, rules::EventKind::Died);

    // While it falls, both bats have their places, and it sinks
    RecordingCanvas canvas = drawn(on, fight, died + 1);
    CHECK(canvas.callsOfPicture("enemies/drip_bat").size() == 2);
    const table::Ms fall = table::timingOf(rules::EventKind::Died).length;
    canvas = drawn(on, fight, died + fall / 2);
    const std::vector<Call> figures =
        canvas.callsOfPicture("enemies/drip_bat");
    REQUIRE(figures.size() == 2);
    CHECK(figures[0].box.height < figures[1].box.height);

    // Then the living one has the table to itself, frenzied
    canvas = drawn(on, fight, START + LATER);
    CHECK(canvas.callsOfPicture("enemies/drip_bat").size() == 1);
    CHECK(timesIn(canvas.textsInside(table::enemyBoxes(1)[0]),
                  "Right Drip Bat") == 1);
    CHECK(on.differences().empty());
}

TEST_CASE("Enemies called in arrive from above, with a tab that says so")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::FightSetup setup = setupWith(starterDeck(), {"swarm_mother"});
    setup.health = 300;
    setup.maxHealth = 300;
    rules::Fight fight(catalog, setup);
    CardTable on(catalog);
    std::size_t before = 0;
    for (int turn = 0; turn < 6; ++turn)
    {
        on.update(fight, 0);
        before = fight.events().size();
        choose(fight, rules::Choice::endTurn());
        on.reset();
        if (lastEvent(fight, rules::EventKind::Arrived) != nullptr &&
            fight.view().enemies.size() > 1)
        {
            break;
        }
    }
    REQUIRE(fight.view().enemies.size() > 1);

    // Play the turn that called them out again, from the table as it was
    rules::Fight again(catalog, setup);
    for (std::size_t choice = 0; choice + 1 < fight.choices().size();
         ++choice)
    {
        choose(again, fight.choices()[choice]);
    }
    on.reset();
    on.update(again, 0);
    choose(again, rules::Choice::endTurn());
    on.update(again, START);
    const table::Ms arrives =
        beatOf(again, before, rules::EventKind::Arrived);
    const RecordingCanvas canvas = drawn(on, again, arrives + 1);
    const std::vector<Call> bats = canvas.callsOfPicture("enemies/drip_bat");
    REQUIRE_FALSE(bats.empty());
    const std::vector<Box> boxes = table::enemyBoxes(
        canvas.callsOfPicture("enemies/swarm_mother").size() + bats.size());
    CHECK(bats[0].box.y < boxes[1].y);
    const RecordingCanvas after = drawn(on, again, START + LATER);
    CHECK(timesIn(after.texts(), "Arrived") >= 1);
    CHECK(on.differences().empty());
}

TEST_CASE("From the look survey, a lost fight dims the table and shows a "
          "framed \"You lost\" with Continue, clear of every creature's name")
{
    const rules::Catalog& catalog = realData().catalog;
    const std::vector<std::string> foes = {"unlit", "drip_bat"};
    for (const bool inRun : {true, false})
    {
        CAPTURE(inRun);
        rules::FightSetup setup = setupWith(SWINGS_AND_BRACES, foes);
        setup.takeBacks = !inRun;
        rules::Fight fight(catalog, setup);
        choose(fight, rules::Choice::setHealth(1, rules::NO_TARGET));
        const std::string leave = inRun ? "Continue" : "New Fight";
        CardTable on(catalog, leave);
        on.update(fight, 0);
        const std::size_t before = fight.events().size();
        choose(fight, rules::Choice::endTurn());
        REQUIRE(fight.view().over);
        REQUIRE_FALSE(fight.view().won);
        on.update(fight, START);
        const table::Ms lost =
            beatOf(fight, before, rules::EventKind::FightLost);

        // The veil over the table, drawn after its figures: a fill of the
        // whole screen, and how dark it is, or 0
        const auto veilOf = [](const RecordingCanvas& frame)
        {
            Call veil;
            for (const Call& call : frame.callsOf(CallKind::FillBox))
            {
                veil = call.box == SCREEN ? call : veil;
            }
            return veil;
        };

        // Nothing of it before its beat; as its beat starts its dialog is
        // there, and the table dims as it comes in
        RecordingCanvas canvas = drawn(on, fight, lost - 1);
        CHECK(timesIn(canvas.texts(), "You lost") == 0);
        canvas = drawn(on, fight, lost + 1);
        CHECK(canvas.callsWithText("You lost").size() == 1);
        const int dimming = veilOf(canvas).color.a;

        // Once it's in: no banner across the creatures, a veil over the
        // whole table, the figures and their names among it, and over it a
        // framed dialog, in the middle, with the button that leaves
        canvas = drawn(on, fight, START + LATER);
        CHECK(timesIn(canvas.texts(), "You've lost.") == 0);
        const std::vector<Call> said = canvas.callsWithText("You lost");
        REQUIRE(said.size() == 1);
        CHECK(said[0].color.a == 255);
        const std::size_t veil = veilOf(canvas).place;
        CHECK(veilOf(canvas).color.a > dimming);
        const std::vector<Call> unlit = canvas.callsOfPicture("enemies/unlit");
        REQUIRE(unlit.size() == 1);
        CHECK(veil > unlit[0].place);
        const Box dialog = table::endBox(
            canvas.lineWidth("You lost", table::END_HEADING, Weight::SemiBold),
            canvas.lineHeight(table::END_HEADING)).frame;
        int frames = 0;
        for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
        {
            frames += call.box == dialog && call.place > veil &&
                      call.color.a == 255 && call.thickness >= 2;
        }
        CHECK(frames == 1);
        CHECK(timesIn(canvas.textsInside(dialog), "You lost") == 1);
        CHECK(timesIn(canvas.textsInside(table::END_BUTTON), leave) == 1);
        CHECK(timesIn(canvas.texts(), leave) == 1);

        // Here it covers neither creature's name, nor what's under its feet
        for (std::size_t place = 0; place < foes.size(); ++place)
        {
            const table::EnemyParts parts = table::enemyParts(foes, place);
            for (const Box& part : {parts.name, parts.panel})
            {
                CHECK((part.y + part.height <= dialog.y ||
                       part.y >= dialog.y + dialog.height ||
                       part.x + part.width <= dialog.x ||
                       part.x >= dialog.x + dialog.width));
            }
        }
        const std::vector<Call> named = canvas.callsWithText("The Unlit");
        REQUIRE(named.size() == 1);
        CHECK(named[0].place < veil);

        // Its button leaves the fight, and End Turn's place no longer does
        const Point button = table::middleOf(table::END_BUTTON);
        const Point endTurn = table::middleOf(table::END_TURN_BUTTON);
        on.press(endTurn, fight, START + LATER);
        CHECK(on.release(endTurn, fight, START + LATER) == CardTable::Asked{});
        on.press(button, fight, START + LATER);
        CHECK(on.release(button, fight, START + LATER) ==
              CardTable::Asked{CardTable::Asked::Kind::Leave});
    }
}

TEST_CASE("Every fight against each foe plays out to its View, choice by "
          "choice, whether it's watched or skipped")
{
    const rules::Catalog& catalog = realData().catalog;
    for (const char* foe : {"pale_crawler", "drip_bat", "tunnel_worm",
                            "swarm_mother"})
    {
        CAPTURE(foe);
        rules::FightSetup setup = firstFight();
        setup.enemies = {foe};
        if (std::string(foe) == "drip_bat")
        {
            setup.enemies.push_back("drip_bat");
        }
        setup.deck = {"pick_swing", "brace", "trim_the_wick", "chisel_strike",
                      "thrown_rock", "rockfall", "rope_line", "lamp_oil",
                      "flare", "douse", "chalk_the_wall", "belay_rig",
                      "night_eyes", "heavy_hammer", "blind_swing"};
        setup.finds = {"glowstone", "old_helmet"};
        rules::Fight fight(catalog, setup);
        CardTable on(catalog);
        table::Ms now = START;
        on.update(fight, now);
        for (int step = 0; step < 300 && !fight.view().over; ++step)
        {
            // The first card that can be played, at the first living enemy,
            // or else the end of the turn
            const rules::FightView view = fight.view();
            rules::Choice choice = rules::Choice::endTurn();
            for (int card = 0; card < static_cast<int>(view.hand.size()) &&
                               choice.kind == rules::ChoiceKind::EndTurn;
                 ++card)
            {
                for (int target = -1;
                     target < static_cast<int>(view.enemies.size());
                     ++target)
                {
                    if (fight.canApply(rules::Choice::play(card, target)))
                    {
                        choice = rules::Choice::play(card, target);
                        break;
                    }
                }
            }
            choose(fight, choice);
            on.update(fight, now);

            // Every other choice is watched to its end, and the rest are
            // skipped with a press
            if (step % 2 == 0)
            {
                now += LATER;
                on.update(fight, now);
            }
            else
            {
                on.press({1, 700}, fight, now + 1);
                on.release({1, 700}, fight, now + 2);
                now += 3;
            }
            CHECK_FALSE(on.playing());
            CHECK(on.differences().empty());
        }
    }
}
