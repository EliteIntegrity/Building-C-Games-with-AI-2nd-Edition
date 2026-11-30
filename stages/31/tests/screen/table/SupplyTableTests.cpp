// Our own tests of the card table with a fight's supplies, from Chapter 31,
// beside the contract's in contracts/Chapter31TellTests.cpp: the mark on a
// supply risen out of the fan and picked up, as on one at rest; and the
// Debug check, that the numbers shown once a choice is played out are the
// View's, which holds for a fight with supplies, and would catch a supply
// played out wrong.
#include <cstddef>   // std::size_t, for places among the events
#include <string>    // std::string, for ids and differences
#include <vector>    // std::vector, for decks, events and calls
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/CardTable.h"
#include "screen/table/Shown.h"
#include "words/Words.h"
#include "../../contracts/Chapter23Helpers.h"
#include "../../contracts/DataHelpers.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

using namespace screen::draw;
using screen::table::CardTable;
namespace table = screen::table;

namespace
{

// Long enough for any choice to be played out
constexpr table::Ms LATER = 600000;

// A fight of the real data against the Pale Crawler, with this deck drawn
// in its order, and Lamp Oil and Flare as its supplies
rules::Fight supplied(const std::vector<std::string>& deck)
{
    rules::FightSetup setup = setupWith(deck, {"pale_crawler"});
    setup.supplies = {"lamp_oil", "flare"};
    REQUIRE(rules::checkSetup(realData().catalog, setup) == "");
    return rules::Fight(realData().catalog, setup);
}

// The place in the hand of the card with this number, or -1
int placeOf(const rules::FightView& view, int number)
{
    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        if (view.hand[place].number == number)
        {
            return static_cast<int>(place);
        }
    }
    return -1;
}

// The fight as the table shows it once these events, from this place on,
// are each applied to the View the fight had before them, as the table
// plays them out
table::Shown playedOut(const rules::FightView& before,
                       const std::vector<rules::Event>& events,
                       std::size_t from, const rules::FightView& end)
{
    table::Shown shown = table::shownOf(
        before, std::vector<rules::Event>(
                    events.begin(), events.begin() +
                                        static_cast<std::ptrdiff_t>(from)));
    for (std::size_t event = from; event < events.size(); ++event)
    {
        table::apply(shown, events[event], end, START);
    }
    return shown;
}

}

TEST_CASE("A fight with supplies plays out to its View, choice by choice, "
          "whether it's watched or skipped")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight = supplied({"pick_swing", "brace", "lamp_oil",
                                   "brace", "pick_swing", "brace",
                                   "pick_swing", "brace"});
    const std::vector<int> supplies = fight.view().supplies;
    REQUIRE(supplies.size() == 2);
    CardTable on(catalog);
    table::Ms now = START;
    on.update(fight, now);

    // The first turn ends with both supplies kept, the second plays one,
    // and then the first card that can be played, a supply last, each
    // watched to its end or skipped with a press
    bool kept = false;
    bool played = false;
    for (int step = 0; step < 300 && !fight.view().over; ++step)
    {
        const rules::FightView view = fight.view();
        rules::Choice choice = rules::Choice::endTurn();
        if (view.turn == 2 && placeOf(view, supplies[0]) >= 0)
        {
            choice = rules::Choice::play(placeOf(view, supplies[0]),
                                         rules::NO_TARGET);
        }
        else if (view.turn > 2)
        {
            for (int card = static_cast<int>(view.hand.size()) - 1;
                 card >= 0 && choice.kind == rules::ChoiceKind::EndTurn;
                 --card)
            {
                for (int target = rules::NO_TARGET;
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
        }
        played = played || (choice.kind == rules::ChoiceKind::Play &&
                            view.hand[static_cast<std::size_t>(choice.card)]
                                    .number == supplies[0]);
        choose(fight, choice);
        kept = kept || (choice.kind == rules::ChoiceKind::EndTurn &&
                        placeOf(fight.view(), supplies[1]) >= 0);
        on.update(fight, now);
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
    CHECK(kept);
    CHECK(played);
    CHECK(fight.view().over);
}

TEST_CASE("The Debug check would catch a supply played out wrong")
{
    rules::Fight fight = supplied(copies("brace", 6));
    const int oil = fight.view().supplies[0];

    // The turn's end, played out right, keeps both supplies, as the View
    const rules::FightView before = fight.view();
    const std::size_t from = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    const std::vector<rules::Event>& events = fight.events();
    CHECK(table::differences(playedOut(before, events, from, fight.view()),
                             fight.view())
              .empty());

    // A table that discarded the supplies with the rest of the hand, as a
    // card that isn't Kept is, shows a hand that isn't the View's
    std::vector<rules::Event> discarding = events;
    rules::Event discarded{rules::EventKind::Discarded};
    discarded.card = rules::Card{"lamp_oil", oil};
    discarding.insert(discarding.begin() +
                          static_cast<std::ptrdiff_t>(from) + 1,
                      discarded);
    const std::vector<std::string> wrong = table::differences(
        playedOut(before, discarding, from, fight.view()), fight.view());
    REQUIRE_FALSE(wrong.empty());
    CHECK(wrong.front().find("hand") == 0);

    // A supply played, played out right, is on the used-up pile, as the
    // View says; one whose UsedUp never played out is still being played
    const rules::FightView ready = fight.view();
    const std::size_t played = fight.events().size();
    choose(fight, rules::Choice::play(placeOf(ready, oil), rules::NO_TARGET));
    CHECK(table::differences(
              playedOut(ready, fight.events(), played, fight.view()),
              fight.view())
              .empty());
    std::vector<rules::Event> lost;
    for (std::size_t event = 0; event < fight.events().size(); ++event)
    {
        if (event < played ||
            fight.events()[event].kind != rules::EventKind::UsedUp)
        {
            lost.push_back(fight.events()[event]);
        }
    }
    CHECK_FALSE(table::differences(
                    playedOut(ready, lost, played, fight.view()),
                    fight.view())
                    .empty());
}

TEST_CASE("A supply keeps its mark risen out of the fan and picked up")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight = supplied(copies("brace", 6));
    CardTable on(catalog);
    on.reset();
    const Point oil = cardAt(on, fight, "Lamp Oil");

    // Risen, upright, as the pointer is on it
    on.point(oil, fight, START);
    const RecordingCanvas risen = drawnTable(on, fight);
    const std::vector<Call> marks = risen.callsWithText(words::SUPPLY);
    REQUIRE(marks.size() == 2);
    const std::vector<Call> name = risen.callsWithText("Lamp Oil");
    REQUIRE(name.size() == 1);
    CHECK(name[0].turns.empty());
    int upright = 0;
    for (const Call& mark : marks)
    {
        upright += mark.turns.empty() ? 1 : 0;
    }
    CHECK(upright == 1);

    // Picked up, with a click, it's still marked, and still once
    on.press(oil, fight, START);
    on.release(oil, fight, START + 40);
    const RecordingCanvas picked = drawnTable(on, fight, START + 100);
    CHECK(picked.callsWithText(words::SUPPLY).size() == 2);
    CHECK(picked.callsWithText("Lamp Oil").size() == 1);
}
