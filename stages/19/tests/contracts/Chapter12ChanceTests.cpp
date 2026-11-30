// Chapter 12's tests of chances: a pattern names a chance as it names a
// move, and the move is picked as the enemy plans, from the Fights stream,
// so it repeats from a seed and never touches the shuffles. The exact places
// pick() gives are in Chapter12RngTests.cpp
#include <cstddef>   // std::size_t, for counting turns
#include <cstdint>   // std::uint64_t, for the streams' counts
#include <optional>  // std::nullopt, for what an intention leaves out
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for decks, plans and events
#include "doctest/doctest.h"
#include "Chapter12Helpers.h"

using namespace rules;
using Plans = std::vector<std::string>;

// The moves the enemy at this place plans, turn by turn, over this many
// turns, ending each turn after its plan is seen
static Plans plansOver(Fight& fight, int turns, std::size_t enemy = 0)
{
    Plans plans;
    for (int turn = 1; turn <= turns; ++turn)
    {
        plans.push_back(fight.state().enemies.at(enemy).planned);
        if (turn < turns)
        {
            REQUIRE(fight.apply(Choice::endTurn()));
        }
    }
    return plans;
}

TEST_CASE("A chance picks its move as the turn starts, from the Fights stream")
{
    // From seed 0, Whim's picks are 1, 0, 1 and 2: Cover, Jab, Cover and
    // Taunt. The Gambler's pattern is Whim and then Jab, so Whim picks only
    // on odd turns, and only then is a number drawn
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup = setupWith(copies("brace", 50), {"gambler"});
    Fight fight(catalog, setup);
    const Plans plans = {"cover", "jab", "jab", "jab",
                         "cover", "jab", "taunt", "jab"};
    const std::vector<std::uint64_t> used = {1, 1, 2, 2, 3, 3, 4, 4};
    std::vector<Event> moved;
    for (std::size_t turn = 0; turn < plans.size(); ++turn)
    {
        CAPTURE(turn);
        CHECK(plansOf(fight) == Plans{plans[turn]});
        CHECK(fight.state().fightStream.used() == used[turn]);
        const std::vector<Event> events = choose(fight, Choice::endTurn());
        moved.insert(moved.end(), events.begin(), events.end());
    }

    // and it makes the moves it planned. Its Jabs hit for 3, and for 5 on
    // the eighth turn, in the Dark
    CHECK(movesOf(catalog, fight, moved) ==
          Plans{"0:cover", "0:jab", "0:jab", "0:jab", "0:cover", "0:jab",
                "0:taunt", "0:jab"});
    CHECK(amountsOf(moved, EventKind::Damaged) ==
          std::vector<int>{3, 3, 3, 3, 5});
    CHECK(fight.state().health == 33);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The same seed picks the same moves, and another seed others")
{
    const Catalog catalog = chapter12Catalog();
    FightSetup setup = setupWith(copies("brace", 30), {"gambler"});
    Fight first(catalog, setup);
    Fight again(catalog, setup);
    const Plans plans = plansOver(first, 5);
    CHECK(plans == Plans{"cover", "jab", "jab", "jab", "cover"});
    CHECK(plansOver(again, 5) == plans);
    CHECK(eventTexts(again.events()) == eventTexts(first.events()));
    CHECK(again.hash() == first.hash());

    // From seed 7, Whim's picks are 0, 1 and 0: Jab, Cover and Jab
    setup.seed = 7;
    Fight other(catalog, setup);
    CHECK(plansOver(other, 5) == Plans{"jab", "jab", "cover", "jab", "jab"});
    CHECK(other.hash() != first.hash());
}

TEST_CASE("Chances never touch the shuffles")
{
    // The same shuffled deck against the Gambler and against the dummy,
    // which never moves: the piles are the same, turn by turn, though only
    // the Gambler draws from the Fights stream
    const Catalog catalog = chapter12Catalog();
    FightSetup setup = firstFight();
    setup.enemies = {"gambler"};
    Fight chancy(catalog, setup);
    setup.enemies = {"dummy"};
    Fight plain(catalog, setup);
    for (int turn = 1; turn <= 5; ++turn)
    {
        CAPTURE(turn);
        CHECK(chancy.state().hand == plain.state().hand);
        CHECK(chancy.state().drawPile == plain.state().drawPile);
        CHECK(chancy.state().discardPile == plain.state().discardPile);
        CHECK(chancy.state().shuffleStream.used() ==
              plain.state().shuffleStream.used());
        REQUIRE(chancy.apply(Choice::endTurn()));
        REQUIRE(plain.apply(Choice::endTurn()));
    }
    CHECK(chancy.state().fightStream.used() == 3);
    CHECK(plain.state().fightStream.used() == 0);
}

TEST_CASE("Two enemies' chances pick from left to right, as they plan")
{
    // Seed 0's first four picks, 1, 0, 1 and 2, go to the left Gambler, the
    // right one, and then on the third turn, the left and the right again
    const Catalog catalog = chapter12Catalog();
    Fight fight(catalog,
                setupWith(copies("brace", 20), {"gambler", "gambler"}));
    CHECK(plansOf(fight) == Plans{"cover", "jab"});
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(plansOf(fight) == Plans{"jab", "jab"});
    CHECK(fight.state().fightStream.used() == 2);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(plansOf(fight) == Plans{"cover", "taunt"});
    CHECK(fight.state().fightStream.used() == 4);
}

TEST_CASE("A chance is picked in the Dim and the Dark too, and hidden")
{
    // Seed 0's Cover, as the Dim shows it, and as the Canary Cage shows it
    // in full there. The Dark shows only that the Gambler will move, and
    // its Jab, on the second turn, deals 3 and the Dark's 2 more
    const Catalog catalog = chapter12Catalog();
    FightSetup setup = setupWithFinds(copies("brace", 20), {"gambler"}, {});
    setup.light = 2;
    Fight dim(catalog, setup);
    CHECK(plansOf(dim) == Plans{"cover"});
    CHECK(dim.seenIntention(0) == Intention{MoveKind::Guard, std::nullopt});
    setup.finds = {"canary_cage"};
    CHECK(Fight(catalog, setup).seenIntention(0) ==
          Intention{.kind = MoveKind::Guard, .amount = 5, .move = "cover"});

    setup.finds.clear();
    setup.light = 0;
    Fight dark(catalog, setup);
    CHECK(plansOf(dark) == Plans{"cover"});
    CHECK(dark.state().fightStream.used() == 1);
    CHECK(dark.seenIntention(0) == Intention{.acts = true});
    REQUIRE(dark.apply(Choice::endTurn()));
    CHECK(plansOf(dark) == Plans{"jab"});
    CHECK(amountsOf(choose(dark, Choice::endTurn()), EventKind::Damaged) ==
          std::vector<int>{5});
}

TEST_CASE("A rule may make a chance, which picks the move as the rule acts")
{
    // Alone, the Brooder makes its Tantrum, whose first pick from seed 0 is
    // Rage. Then it pecks, as its pattern says, and draws no more
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup = setupWith(copies("brace", 20), {"brooder"});
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"rage"});
    CHECK(fight.state().enemies[0].rulesUsed == std::vector<int>{0});
    CHECK(fight.state().fightStream.used() == 1);
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 8, .move = "rage"});
    CHECK(amountsOf(choose(fight, Choice::endTurn()), EventKind::Damaged) ==
          std::vector<int>{8});
    CHECK(plansOf(fight) == Plans{"peck"});
    CHECK(fight.state().fightStream.used() == 1);

    // With a husk beside it, it isn't alone, and draws nothing until it is
    Fight paired(catalog, setupWith(copies("pick_swing", 20),
                                    {"brooder", "husk"}));
    CHECK(plansOf(paired) == Plans{"peck", ""});
    CHECK(paired.state().fightStream.used() == 0);
    REQUIRE(paired.apply(Choice::play(0, 1)));
    REQUIRE(paired.apply(Choice::endTurn()));
    CHECK(plansOf(paired) == Plans{"rage", ""});
    CHECK(paired.state().fightStream.used() == 1);
}
