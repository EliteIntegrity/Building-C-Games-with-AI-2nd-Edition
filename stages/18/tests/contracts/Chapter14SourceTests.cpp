// Chapter 14's tests of where each number came from: a Damaged or
// GuardGained event's by, who acted, and its id, the card, move or find whose
// effect made it, for a card, an enemy's move, a find's trigger, a piece of
// Gear's, an enemy's own trigger and a Bleed, even one inside another
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, plans and events
#include "doctest/doctest.h"
#include "Chapter14Helpers.h"

using namespace rules;
using Plans = std::vector<std::string>;
using Texts = std::vector<std::string>;

// Ends the turn, and gives back the events up to the next turn's start
static std::vector<Event> endOfTurn(Fight& fight)
{
    return splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
        .first;
}

// The events of a fight's start, up to its first turn, as explainedTexts()
// writes them
static Texts startOf(const Fight& fight)
{
    return explainedTexts(
        splitAt(fight.events(), EventKind::TurnStarted).first);
}

TEST_CASE("A card's hits and Guard come from the hero and the card")
{
    // Shield Enemy's Guard lands on the dummy, and Backfire's hit on the
    // hero, past a Brace's Guard, but both are the hero's and the card's
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup = setupWith(
        {"pick_swing", "brace", "shield_enemy", "backfire", "brace"},
        {"dummy"});
    Fight fight(catalog, setup);
    CHECK(explainedTexts(choose(fight, Choice::play(0, 0))) ==
          Texts{"Damaged @0 5 by hero pick_swing: base 5"});
    CHECK(explainedTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"GuardGained 4 by hero brace: base 4"});
    CHECK(explainedTexts(choose(fight, Choice::play(0, 0))) ==
          Texts{"GuardGained @0 6 by hero shield_enemy: base 6"});
    const std::vector<Event> backfire =
        choose(fight, Choice::play(0, NO_TARGET));
    CHECK(explainedTexts(backfire) ==
          Texts{"Damaged 6 blocked 4 by hero backfire: base 10",
                "GuardGained 4 by hero backfire: base 4"});
    const Event hit = eventsOf(backfire, EventKind::Damaged).at(0);
    CHECK(hit.who == HERO);
    CHECK(hit.by == HERO);
    CHECK(hit.id == "backfire");
    checkEventsAddUp(fight, setup);

    // Every enemy's hit, and each random one's, is the card's
    const FightSetup two =
        setupWith({"sweep", "wild_throw", "brace"}, {"dummy", "husk"});
    Fight swept(catalog, two);
    CHECK(explainedTexts(choose(swept, Choice::play(0, NO_TARGET))) ==
          Texts{"Damaged @0 4 by hero sweep: base 4",
                "Damaged @1 3 by hero sweep: base 4"});
    CHECK(explainedTexts(choose(swept, Choice::play(0, NO_TARGET))) ==
          Texts{"Damaged @0 3 by hero wild_throw: base 3",
                "Damaged @0 3 by hero wild_throw: base 3"});
    checkEventsAddUp(swept, two);
}

TEST_CASE("An enemy's move's hits and Guard come from the enemy and the move")
{
    // The brute, second from the left, smashes, and then guards itself
    const Catalog catalog = chapter14Catalog();
    Fight brute(catalog, setupWith(copies("brace", 10), {"dummy", "brute"}));
    CHECK(explainedTexts(endOfTurn(brute)) ==
          Texts{"Damaged 10 by @1 smash: base 10",
                "GuardGained @1 5 by @1 smash: base 5"});

    // The Swarm Mother's Shelter guards her and the Drip Bat still alive,
    // which then swoops with its frenzy's 2 Might, from seed 0 in the
    // fourth turn
    FightSetup setup = setupWith(copies("pick_swing", 25), {"swarm_mother"});
    setup.light = 10;
    Fight mother(catalog, setup);
    endTurns(mother, 3);
    REQUIRE(plansOf(mother) == Plans{"shelter", "swoop", "swoop"});
    REQUIRE(mother.apply(Choice::play(0, 1)));
    REQUIRE(mother.apply(Choice::play(0, 1)));
    const std::vector<Event> events = endOfTurn(mother);
    CHECK(explainedTexts(events) ==
          Texts{"GuardGained @0 6 by @0 shelter: base 6",
                "GuardGained @2 6 by @0 shelter: base 6",
                "Damaged 5 by @2 swoop: base 3, might 2"});
    const Event sheltered = eventsOf(events, EventKind::GuardGained).at(1);
    CHECK(sheltered.who == 2);
    CHECK(sheltered.by == 0);
    CHECK(sheltered.id == "shelter");
    checkEventsAddUp(mother, setup);
}

TEST_CASE("A find's triggers' hits and Guard come from the hero and the find")
{
    // The Old Helmet's Guard, with the 2 Footing the Hobnail Boots give
    // first, and the Blasting Cap's hits, as the fight starts
    const Catalog catalog = chapter14Catalog();
    Fight helmet(catalog,
                 setupWithFinds(copies("brace", 10), {"dummy"},
                                {"hobnail_boots", "old_helmet"}));
    CHECK(startOf(helmet) ==
          Texts{"GuardGained 8 by hero old_helmet: base 6, footing 2"});
    Fight cap(catalog, setupWithFinds(copies("brace", 10), {"dummy", "husk"},
                                      {"blasting_cap"}));
    CHECK(startOf(cap) == Texts{"Damaged @0 3 by hero blasting_cap: base 3",
                                "Damaged @1 3 by hero blasting_cap: base 3"});

    // The Scar Charm's Guard as the Crawler's Bite hurts the hero, and the
    // Cursed Coin's hit on the hero as the fight is won
    Fight scarred(catalog, setupWithFinds(copies("brace", 10),
                                          {"pale_crawler"}, {"scar_charm"}));
    CHECK(explainedTexts(endOfTurn(scarred)) ==
          Texts{"Damaged 6 by @0 bite: base 6",
                "GuardGained 2 by hero scar_charm: base 2"});
    const FightSetup coin =
        setupWithFinds({"pick_swing", "brace"}, {"husk"}, {"cursed_coin"});
    Fight cursed(catalog, coin);
    CHECK(explainedTexts(choose(cursed, Choice::play(0, 0))) ==
          Texts{"Damaged @0 3 by hero pick_swing: base 5",
                "Damaged 5 by hero cursed_coin: base 5"});
    CHECK(cursed.state().won);
    checkEventsAddUp(cursed, coin);
}

TEST_CASE("A piece of Gear's triggers' come from the hero and the Gear card")
{
    // The Belay Rig's Guard as the next turn starts, and the Ember Trap's
    // hits as the turn ends
    const Catalog catalog = chapter14Catalog();
    Fight rig(catalog, setupWith({"belay_rig", "brace", "brace"}, {"dummy"}));
    REQUIRE(rig.apply(Choice::play(0, NO_TARGET)));
    CHECK(explainedTexts(choose(rig, Choice::endTurn())) ==
          Texts{"GuardGained 3 by hero belay_rig: base 3"});
    Fight trap(catalog, setupWith({"ember_trap", "brace"}, {"dummy"}));
    REQUIRE(trap.apply(Choice::play(0, NO_TARGET)));
    CHECK(explainedTexts(endOfTurn(trap)) ==
          Texts{"Damaged @0 2 by hero ember_trap: base 2"});

    // A card played makes its own Guard, and then Tally's comes, its own
    // too, each with the hero's Footing
    const FightSetup setup =
        setupWith({"stance", "tally", "brace", "brace"}, {"dummy"});
    Fight tally(catalog, setup);
    REQUIRE(tally.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(tally.apply(Choice::play(0, NO_TARGET)));
    CHECK(explainedTexts(choose(tally, Choice::play(0, NO_TARGET))) ==
          Texts{"GuardGained 6 by hero brace: base 4, footing 2",
                "GuardGained 3 by hero tally: base 1, footing 2"});
    checkEventsAddUp(tally, setup);
}

TEST_CASE("An enemy's own trigger's come from the enemy, with no id")
{
    // The turtle's Guard as each turn starts
    const Catalog catalog = chapter14Catalog();
    Fight turtle(catalog, setupWith(copies("brace", 10), {"turtle"}));
    CHECK(explainedTexts(turtle.events()) ==
          Texts{"GuardGained @0 3 by @0: base 3"});
    const Event guard =
        eventsOf(turtle.events(), EventKind::GuardGained).at(0);
    CHECK(guard.by == 0);
    CHECK(guard.id.empty());

    // The Bramble's hit back, which comes inside the Pick Swing that hurts
    // it, and has the Dark's part in the Dark. The Scar Charm's Guard comes
    // inside that, and each says what made it
    FightSetup setup =
        setupWithFinds({"pick_swing", "brace"}, {"bramble"}, {"scar_charm"});
    Fight bramble(catalog, setup);
    CHECK(explainedTexts(choose(bramble, Choice::play(0, 0))) ==
          Texts{"Damaged @0 5 by hero pick_swing: base 5",
                "Damaged 2 by @0: base 2",
                "GuardGained 2 by hero scar_charm: base 2"});
    checkEventsAddUp(bramble, setup);
    setup.light = 0;
    Fight dark(catalog, setup);
    CHECK(explainedTexts(choose(dark, Choice::play(0, 0))) ==
          Texts{"Damaged @0 5 by hero pick_swing: base 5",
                "Damaged 4 by @0: base 2, dark 2",
                "GuardGained 2 by hero scar_charm: base 2"});
}

TEST_CASE("A Bleed's damage comes from its holder, with no id")
{
    // The dummy's Bleed, which Open Wound gave it, and the hero's, which
    // Open Vein gave the hero
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup =
        setupWith({"open_wound", "open_vein", "brace"}, {"dummy"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const std::vector<Event> bled =
        eventsOf(endOfTurn(fight), EventKind::Damaged);
    REQUIRE(bled.size() == 2);
    CHECK(explainedText(bled[0]) == "Damaged 3 by hero: bleed 3");
    CHECK(explainedText(bled[1]) == "Damaged @0 4 by @0: bleed 4");
    for (const Event& event : bled)
    {
        CHECK(event.by == event.who);
        CHECK(event.id.empty());
    }
    checkEventsAddUp(fight, setup);
}
