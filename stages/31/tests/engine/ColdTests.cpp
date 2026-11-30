// Our own tests of the cold, the rule for long fights the owner chose from
// Round 1 of the balance, docs/balance/round-1.md: from turn COLD_TURN of a
// fight, as each of the hero's turns starts, the hero loses 1 health, then
// 2, then 3 and so on, which Guard doesn't stop; and how the card table's
// log, its cues and its tips tell a player of it. The runner's show command
// is held to the same tips in ShowTests.cpp.
#include <string>    // std::string, for the tips and the log
#include <vector>    // std::vector, for the events
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "rules/Part.h"
#include "rules/Record.h"
#include "rules/View.h"
#include "screen/EventCue.h"
#include "screen/PartText.h"
#include "screen/table/Tips.h"
#include "../contracts/TestHelpers.h"

using namespace rules;

namespace
{

// The Damaged events at the hero among these events
std::vector<Event> heroHurt(const std::vector<Event>& events)
{
    std::vector<Event> hurt;
    for (const Event& event : events)
    {
        if (event.kind == EventKind::Damaged && event.who == HERO)
        {
            hurt.push_back(event);
        }
    }
    return hurt;
}

// The light tip's words for this fight now
std::string lightTip(const Fight& fight, const Catalog& catalog)
{
    using Tip = screen::table::Tip;
    return screen::table::tipText(Tip{Tip::Kind::Light}, fight.view(),
                                  catalog);
}

}

TEST_CASE("The cold is a change to the rules, so their version is 4")
{
    CHECK(RULES_VERSION == 4);
    CHECK(COLD_TURN == 30);
    CHECK(coldLoss(COLD_TURN - 1) == 0);
    CHECK(coldLoss(COLD_TURN) == 1);
    CHECK(coldLoss(COLD_TURN + 4) == 5);
}

TEST_CASE("From turn 30, the cold takes 1 health as each turn starts, then "
          "1 more each turn, past Guard, until the fight ends")
{
    // The Dummy never moves, so nothing but the cold hurts the hero
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith({}, {"dummy"}));
    for (int turn = 1; turn < COLD_TURN - 1; ++turn)
    {
        CHECK(heroHurt(choose(fight, Choice::endTurn())).empty());
    }
    REQUIRE(fight.view().turn == COLD_TURN - 1);
    CHECK(fight.view().health == 50);
    CHECK(lightTip(fight, catalog).find(
              "From turn 30, the cold sets in: as each of your turns "
              "starts, you lose 1 health, past Guard, and 1 more each turn "
              "after.") != std::string::npos);

    // Turn 30, 31 and so on: 1, 2 and so on, with the cold its one part
    int health = 50;
    int loss = 1;
    while (!fight.view().over)
    {
        const std::vector<Event> hurt =
            heroHurt(choose(fight, Choice::endTurn()));
        REQUIRE(hurt.size() == 1);
        const Event& cold = hurt[0];
        const int lost = loss < health ? loss : health;
        CHECK(cold.amount == lost);
        CHECK(cold.blocked == 0);
        CHECK(cold.by == HERO);
        CHECK(cold.id.empty());
        CHECK(cold.parts == std::vector<Part>{Part{PartKind::Cold, loss}});
        health -= lost;
        CHECK(fight.view().health == health);
        if (loss == 2)
        {
            // The log says where it came from, and the cue is a hurt
            CHECK(screen::explainedText(cold, false, fight.view(),
                                        catalog) ==
                  "The cold: 2. You lose 2.");
            CHECK(screen::eventCue(cold, catalog) == sound::Cue::CombatHurt);
            CHECK(lightTip(fight, catalog).find(
                      "The cold has set in: as your next turn starts, you "
                      "lose 3 health, past Guard, and 1 more each turn "
                      "after.") != std::string::npos);
        }
        ++loss;
    }

    // 1 to 9 is 45 of the 50, so the tenth turn of it, turn 39, ends it
    CHECK(fight.view().turn == COLD_TURN + 9);
    CHECK(fight.view().health == 0);
    CHECK(lastEvent(fight, EventKind::FightLost) != nullptr);
}
