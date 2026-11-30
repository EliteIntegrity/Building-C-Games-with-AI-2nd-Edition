// Our own tests of the card table's sounds, from Chapter 20, played into
// the recording sound: each event's cue as its beat comes, in order, none
// for what's finished at once or comes late, the cues of picking a card up
// and putting it back and of its buttons, and the Light the mood follows
#include <cstddef>    // std::size_t, for places among the events
#include <optional>   // std::optional, for an event's cue
#include <string>     // std::string, for the cards' ids
#include <vector>     // std::vector, for the hand and the cues
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/EventCue.h"
#include "screen/table/CardTable.h"
#include "screen/table/TableLayout.h"
#include "screen/table/Timings.h"
#include "sound/Cues.h"
#include "../../contracts/RecordingSound.h"
#include "../../contracts/TestHelpers.h"

using screen::draw::Box;
using screen::draw::Point;
using screen::table::CardTable;
using sound::Cue;
namespace table = screen::table;

namespace
{

// A hand of two Pick Swings and three Braces, in that order
const std::vector<std::string> HAND = {"pick_swing", "pick_swing", "brace",
                                       "brace", "brace"};

// A time for the tests to start at, and long enough after it for any
// choice to be played out
constexpr table::Ms START = 1000;
constexpr table::Ms LATER = 600000;

// The middle of a box
Point middleOf(const Box& box)
{
    return Point{box.x + box.width / 2, box.y + box.height / 2};
}

// The cues of the fight's events from this one on, in order, as eventCue()
// gives them, with the Light each LightChanged leaves
std::vector<Cue> cuesFrom(const rules::Fight& fight, std::size_t first,
                          const rules::Catalog& catalog, int light)
{
    screen::CueFacts facts;
    for (const rules::EnemyView& enemy : fight.view().enemies)
    {
        facts.enemies.push_back(enemy.id);
    }
    std::vector<Cue> cues;
    const std::vector<rules::Event>& events = fight.events();
    for (std::size_t place = first; place < events.size(); ++place)
    {
        if (events[place].kind == rules::EventKind::LightChanged)
        {
            light += events[place].amount;
        }
        facts.light = light;
        const std::optional<Cue> cue =
            screen::eventCue(events[place], catalog, facts);
        if (cue.has_value())
        {
            cues.push_back(*cue);
        }
    }
    return cues;
}

// When the beat of the event at this place starts, if the table starts
// playing out the events from the first at START
table::Ms beatAt(const rules::Fight& fight, std::size_t first,
                 std::size_t place)
{
    table::Ms at = START;
    for (std::size_t each = first; each < place; ++each)
    {
        at += table::timingOf(fight.events()[each].kind).gap;
    }
    return at;
}

// A click, a press and a release, at this point, at this time
CardTable::Asked clickAt(CardTable& on, const rules::Fight& fight,
                         Point point, table::Ms now)
{
    on.press(point, fight, now);
    return on.release(point, fight, now + 1);
}

}

TEST_CASE("The table plays each event's cue as its beat comes, in order")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(HAND, {"drip_bat", "drip_bat"}));
    sound::RecordingSound sound;
    CardTable on(catalog);
    on.playThrough(sound);

    // A fight it hasn't seen shows as it is, with nothing to play out
    on.update(fight, 0);
    CHECK(sound.played().empty());

    const std::size_t first = fight.events().size();
    const int light = fight.view().light;
    choose(fight, rules::Choice::play(0, 0));
    const std::vector<Cue> cues = cuesFrom(fight, first, catalog, light);
    REQUIRE(cues.size() >= 2);
    CHECK(cues.front() == Cue::CardsPlayAttack);

    // Each beat plays its cue as it comes, and not before
    std::size_t heard = 0;
    for (std::size_t place = first; place < fight.events().size(); ++place)
    {
        const table::Ms beat = beatAt(fight, first, place);
        on.update(fight, beat);
        CHECK(sound.played().size() >= heard);
        heard = sound.played().size();
    }
    on.update(fight, beatAt(fight, first, fight.events().size()) + 2000);
    CHECK(sound.played() == cues);
    CHECK(sound.timesPlayed(Cue::CombatHit) == 1);

    // and a frame drawn again plays nothing more
    on.update(fight, START + LATER);
    CHECK(sound.played() == cues);
}

TEST_CASE("What the table finishes at once, or plays out late, is silent")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(HAND, {"pale_crawler"}));
    sound::RecordingSound sound;
    CardTable on(catalog);
    on.playThrough(sound);
    on.update(fight, 0);

    // A press finishes the playing out at once, and the cues still to come
    // never play
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START);
    REQUIRE(on.playing());
    const std::size_t atStart = sound.played().size();
    const Point card = middleOf(table::cardBox(0, 5, false));
    on.press(card, fight, START + 5);
    CHECK_FALSE(on.playing());
    on.release(card, fight, START + 6);
    on.update(fight, START + LATER);
    CHECK(sound.played().size() == atStart);

    // A table that isn't drawn while its beats come, as when the log is
    // open over it, plays none of them
    sound.clear();
    choose(fight, rules::Choice::play(0, 0));
    on.update(fight, START + LATER + 1);
    const std::size_t first = sound.played().size();
    on.update(fight, START + 2 * LATER);
    CHECK(sound.played().size() == first);
    CHECK(first <= 1);
}

TEST_CASE("A card picked up and put back plays each, and a button clicks")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(HAND, {"pale_crawler"}));
    sound::RecordingSound sound;
    CardTable on(catalog);
    on.playThrough(sound);
    on.update(fight, 0);

    const Point first = middleOf(table::cardBox(0, 5, false));
    CHECK(clickAt(on, fight, first, START) == CardTable::Asked{});
    CHECK(sound.played() == std::vector<Cue>{Cue::UiPickUp});

    // The card picked up is clicked on where it's lifted, to put it back
    sound.clear();
    const Point lifted = middleOf(table::cardBox(0, 5, true));
    clickAt(on, fight, lifted, START + 10);
    CHECK(sound.played() == std::vector<Cue>{Cue::UiPutBack});

    // A pile opened clicks, and End Turn clicks as it asks to end the turn
    sound.clear();
    clickAt(on, fight, middleOf(table::DISCARD_PILE), START + 20);
    CHECK(sound.played() == std::vector<Cue>{Cue::UiClick});
    clickAt(on, fight, middleOf(table::DISCARD_PILE), START + 30);
    sound.clear();
    const CardTable::Asked asked =
        clickAt(on, fight, middleOf(table::END_TURN_BUTTON), START + 40);
    CHECK(asked.kind == CardTable::Asked::Kind::Choose);
    CHECK(sound.played() == std::vector<Cue>{Cue::UiClick});
}

TEST_CASE("The Light the table shows falls as it plays out the lamp's fall")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(HAND, {"pale_crawler"}));
    CardTable on(catalog);
    on.update(fight, 0);
    const int before = fight.view().light;
    CHECK(on.shownLight() == before);

    const std::size_t first = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    std::size_t fall = first;
    while (fall < fight.events().size() &&
           fight.events()[fall].kind != rules::EventKind::LightChanged)
    {
        ++fall;
    }
    REQUIRE(fall < fight.events().size());
    on.update(fight, START);
    if (beatAt(fight, first, fall) > START)
    {
        CHECK(on.shownLight() == before);
    }
    on.update(fight, beatAt(fight, first, fall));
    CHECK(on.shownLight() == before + fight.events()[fall].amount);
    on.update(fight, START + LATER);
    CHECK(on.shownLight() == fight.view().light);
}
