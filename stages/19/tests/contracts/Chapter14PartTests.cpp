// Chapter 14's tests of the parts of a hit, of a Bleed and of Guard gained:
// the effect's own amount, each status, the Dark and each perk, and the
// floor, in their fixed order, adding up to the whole number, before Guard
// and health take it. Where each number came from is tested in
// Chapter14SourceTests.cpp
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, events and cases
#include "doctest/doctest.h"
#include "Chapter14Helpers.h"

using namespace rules;
using Texts = std::vector<std::string>;

// Ends the turn, and gives back the events up to the next turn's start
static std::vector<Event> endOfTurn(Fight& fight)
{
    return splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
        .first;
}

// Plays these cards, in order, against the dummy, at it if they need a
// target, in a fight at this Light with these finds, and gives back the last
// card's events as explainedTexts() writes them. They're the first hand, so
// there are no more than 5 of them, and they cost no more than 3 Stamina
static Texts lastPlayed(const std::vector<std::string>& cards, int light = 6,
                        const std::vector<std::string>& finds = {})
{
    const Catalog catalog = chapter14Catalog();
    FightSetup setup = setupWithFinds(cards, {"dummy"}, finds);
    setup.light = light;
    Fight fight(catalog, setup);
    std::vector<Event> events;
    for (const std::string& id : cards)
    {
        const bool aimed = needsTarget(*catalog.findCard(id));
        events = choose(fight, Choice::play(0, aimed ? 0 : NO_TARGET));
    }
    checkEventsAddUp(fight, setup);
    return explainedTexts(events);
}

TEST_CASE("A hit's parts are its own amount, then each status's, in order")
{
    // War Cry gives the hero 2 Might, Tremble shakes the hero, Expose
    // exposes the dummy, and Pick Swing deals 5. Rattle shakes the dummy,
    // Stance gives the hero Footing, Open Vein gives the hero Bleed and
    // Lower Guard exposes the hero, none of which counts for the hero's hit
    struct Case
    {
        std::vector<std::string> first;
        std::string parts;
    };
    const std::vector<Case> cases = {
        {{}, "5 by hero pick_swing: base 5"},
        {{"war_cry"}, "7 by hero pick_swing: base 5, might 2"},
        {{"war_cry", "war_cry"}, "9 by hero pick_swing: base 5, might 4"},
        {{"tremble"}, "3 by hero pick_swing: base 5, shaken -2"},
        {{"expose"}, "7 by hero pick_swing: base 5, exposed 2"},
        {{"war_cry", "tremble", "expose"},
         "7 by hero pick_swing: base 5, might 2, shaken -2, exposed 2"},

        // The same order, whatever order the statuses came in
        {{"expose", "tremble", "war_cry"},
         "7 by hero pick_swing: base 5, might 2, shaken -2, exposed 2"},

        // Shaken and Exposed are the same whatever their points
        {{"tremble", "tremble"}, "3 by hero pick_swing: base 5, shaken -2"},
        {{"expose", "expose"}, "7 by hero pick_swing: base 5, exposed 2"},

        // Only the attacker's Might and Shaken, and the target's Exposed
        {{"rattle", "stance", "open_vein", "lower_guard"},
         "5 by hero pick_swing: base 5"}};
    for (const Case& one : cases)
    {
        CAPTURE(one.parts);
        std::vector<std::string> cards = one.first;
        cards.push_back("pick_swing");
        CHECK(lastPlayed(cards) == Texts{"Damaged @0 " + one.parts});
    }

    // As parts: a Status part has its status, and the others have none
    const Catalog catalog = chapter14Catalog();
    Fight fight(catalog, setupWith({"war_cry", "tremble", "expose",
                                    "pick_swing", "brace"},
                                   {"dummy"}));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const std::vector<Event> hits =
        eventsOf(choose(fight, Choice::play(0, 0)), EventKind::Damaged);
    REQUIRE(hits.size() == 1);
    CHECK(hits[0].parts ==
          std::vector<Part>{Part{PartKind::Base, 5},
                            Part{PartKind::Status, 2, Status::Might},
                            Part{PartKind::Status, -2, Status::Shaken},
                            Part{PartKind::Status, 2, Status::Exposed}});
}

TEST_CASE("A hit that would deal less than 0 has a Floor part, last")
{
    // Poke deals 1, and Tap 0, which is still a Base part. A Floor part
    // brings what would be less than 0 up to 0, and comes after everything
    // else, the Dark Charm's part too
    CHECK(lastPlayed({"tremble", "poke"}) ==
          Texts{"Damaged @0 0 by hero poke: base 1, shaken -2, floor 1"});
    CHECK(lastPlayed({"tremble", "expose", "poke"}) ==
          Texts{"Damaged @0 1 by hero poke: base 1, shaken -2, exposed 2"});
    CHECK(lastPlayed({"tap"}) == Texts{"Damaged @0 0 by hero tap: base 0"});
    CHECK(lastPlayed({"tremble", "tap"}) ==
          Texts{"Damaged @0 0 by hero tap: base 0, shaken -2, floor 2"});
    CHECK(lastPlayed({"war_cry", "tap"}) ==
          Texts{"Damaged @0 2 by hero tap: base 0, might 2"});
    CHECK(lastPlayed({"tremble", "tap"}, 0, {"dark_charm"}) ==
          Texts{"Damaged @0 0 by hero tap: base 0, shaken -2, "
                "perk dark_charm 1, floor 1"});

    // An enemy's too: the Glowworm's Nibble of 1, Rattled
    const Catalog catalog = chapter14Catalog();
    Fight glowworm(catalog, setupWith({"rattle", "brace"}, {"glowworm"}));
    REQUIRE(glowworm.apply(Choice::play(0, 0)));
    CHECK(explainedTexts(endOfTurn(glowworm)) ==
          Texts{"Damaged 0 by @0 nibble: base 1, shaken -2, floor 1"});
}

TEST_CASE("An enemy's hit on the hero in the Dark has a Dark part")
{
    // From Light 1, the Crawler bites for 6 in the Dim, and then for 8 in
    // the Dark, 2 of them the Dark's
    const Catalog catalog = chapter14Catalog();
    FightSetup setup = setupWith(copies("brace", 15), {"pale_crawler"});
    setup.light = 1;
    Fight fight(catalog, setup);
    CHECK(explainedTexts(endOfTurn(fight)) ==
          Texts{"Damaged 6 by @0 bite: base 6"});
    CHECK(fight.state().light == 0);
    const std::vector<Event> dark = endOfTurn(fight);
    CHECK(explainedTexts(dark) ==
          Texts{"Damaged 8 by @0 bite: base 6, dark 2"});
    CHECK(eventsOf(dark, EventKind::Damaged).at(0).parts ==
          std::vector<Part>{basePart(6), darkPart()});
    checkEventsAddUp(fight, setup);

    // Guard takes the whole hit
    setup.light = 0;
    Fight braced(catalog, setup);
    REQUIRE(braced.apply(Choice::play(0, NO_TARGET)));
    CHECK(explainedTexts(endOfTurn(braced)) ==
          Texts{"Damaged 4 blocked 4 by @0 bite: base 6, dark 2"});

    // and it comes after the statuses: the Rager's 5 and its 3 Might, and 2
    // for the hero the Marker has just exposed
    FightSetup both = setupWith({}, {"marker", "rager"});
    both.light = 0;
    Fight rager(catalog, both);
    CHECK(explainedTexts(endOfTurn(rager)) ==
          Texts{"Damaged 12 by @1 slam: base 5, might 3, exposed 2, dark 2"});
}

TEST_CASE("Only an enemy's hit on the hero has the Dark's part")
{
    // In the Dark, the hero's Pick Swing has none, nor does Backfire on the
    // hero, nor the Burster's Burst on the enemies, itself among them
    CHECK(lastPlayed({"pick_swing"}, 0) ==
          Texts{"Damaged @0 5 by hero pick_swing: base 5"});
    CHECK(lastPlayed({"backfire"}, 0) ==
          Texts{"Damaged 10 by hero backfire: base 10",
                "GuardGained 4 by hero backfire: base 4"});

    const Catalog catalog = chapter14Catalog();
    FightSetup setup = setupWith({}, {"burster", "dummy"});
    setup.light = 0;
    Fight burster(catalog, setup);
    CHECK(explainedTexts(endOfTurn(burster)) ==
          Texts{"Damaged @0 4 by @0 burst: base 4",
                "Damaged @1 4 by @0 burst: base 4",
                "Damaged 6 by @0 burst: base 4, dark 2"});
}

TEST_CASE("Night Eyes keeps the Dark's part off, and has its own on the hero's")
{
    // In the Dark, with Night Eyes in play, Pick Swing deals 7, Backfire 12
    // to the hero, and the Crawler's Bite only its own 6, into Backfire's 4
    // Guard
    const Catalog catalog = chapter14Catalog();
    FightSetup setup = setupWith(
        {"night_eyes", "pick_swing", "backfire", "brace", "brace"},
        {"pale_crawler"});
    setup.light = 0;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const std::vector<Event> swing = choose(fight, Choice::play(0, 0));
    CHECK(explainedTexts(swing) ==
          Texts{"Damaged @0 7 by hero pick_swing: base 5, perk night_eyes 2"});
    CHECK(eventsOf(swing, EventKind::Damaged).at(0).parts ==
          std::vector<Part>{Part{PartKind::Base, 5},
                            Part{PartKind::Perk, 2, Status::Might,
                                 "night_eyes"}});
    CHECK(explainedTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Damaged 12 by hero backfire: base 10, perk night_eyes 2",
                "GuardGained 4 by hero backfire: base 4"});
    CHECK(explainedTexts(endOfTurn(fight)) ==
          Texts{"Damaged 2 blocked 4 by @0 bite: base 6"});
    checkEventsAddUp(fight, setup);

    // Its perk's part is only in the Dark
    CHECK(lastPlayed({"night_eyes", "pick_swing"}, 1) ==
          Texts{"Damaged @0 5 by hero pick_swing: base 5"});
}

TEST_CASE("Each DarkHitsHarder perk is a part, in the order the hero has it")
{
    // Douse puts the lamp out, and gives the Stamina for two Night Eyes. The
    // Dark Charm, a find, comes first, and then the Gear, in the order it
    // was put in play
    const Catalog catalog = chapter14Catalog();
    FightSetup setup = setupWithFinds(
        {"night_eyes", "douse", "night_eyes", "pick_swing", "brace"},
        {"dummy"}, {"dark_charm"});
    setup.light = 1;
    Fight fight(catalog, setup);
    for (int play = 0; play < 3; ++play)
    {
        REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    }
    const std::vector<Event> swing = choose(fight, Choice::play(0, 0));
    CHECK(explainedTexts(swing) ==
          Texts{"Damaged @0 10 by hero pick_swing: base 5, "
                "perk dark_charm 1, perk night_eyes 2, perk night_eyes 2"});
    CHECK(eventsOf(swing, EventKind::Damaged).at(0).parts ==
          std::vector<Part>{basePart(5), perkPart("dark_charm", 1),
                            perkPart("night_eyes", 2),
                            perkPart("night_eyes", 2)});

    // The same find twice is two parts, and they come after the statuses'
    CHECK(lastPlayed({"pick_swing"}, 0, {"dark_charm", "dark_charm"}) ==
          Texts{"Damaged @0 7 by hero pick_swing: base 5, perk dark_charm 1, "
                "perk dark_charm 1"});
    CHECK(lastPlayed({"war_cry", "tremble", "expose", "pick_swing"}, 0,
                     {"dark_charm"}) ==
          Texts{"Damaged @0 8 by hero pick_swing: base 5, might 2, "
                "shaken -2, exposed 2, perk dark_charm 1"});

    // The perks that don't change a hit have no part in one: the Brass
    // Compass's MapSight, the Canary Cage's SeeIntentionsInDim and the
    // Lucky Carabiner's SurviveOnce
    CHECK(lastPlayed({"pick_swing"}, 0,
                     {"brass_compass", "canary_cage", "lucky_carabiner"}) ==
          Texts{"Damaged @0 5 by hero pick_swing: base 5"});

    // A find that's broken has no perks, so no parts: the Cracked Lens adds
    // 3 in the Dark, until it keeps the hero at 1 against the Crawler's 8
    FightSetup lens = setupWithFinds(copies("pick_swing", 10),
                                     {"pale_crawler"}, {"cracked_lens"});
    lens.health = 5;
    lens.light = 0;
    Fight cracked(catalog, lens);
    CHECK(explainedTexts(choose(cracked, Choice::play(0, 0))) ==
          Texts{"Damaged @0 8 by hero pick_swing: base 5, "
                "perk cracked_lens 3"});
    const std::vector<Event> bitten = endOfTurn(cracked);
    CHECK(explainedTexts(bitten) ==
          Texts{"Damaged 4 by @0 bite: base 6, dark 2"});
    CHECK(eventsOf(bitten, EventKind::FindBroke).size() == 1);
    CHECK(explainedTexts(choose(cracked, Choice::play(0, 0))) ==
          Texts{"Damaged @0 5 by hero pick_swing: base 5"});
    checkEventsAddUp(cracked, lens);
}

TEST_CASE("Guard's parts are its own amount and the giver's Footing")
{
    // Stance gives the hero 2 Footing, and Crouch gives 0 Guard, and so
    // none at all without Footing. Nothing else counts for a Guard
    CHECK(lastPlayed({"brace"}) ==
          Texts{"GuardGained 4 by hero brace: base 4"});
    CHECK(lastPlayed({"stance", "brace"}) ==
          Texts{"GuardGained 6 by hero brace: base 4, footing 2"});
    CHECK(lastPlayed({"stance", "stance", "brace"}) ==
          Texts{"GuardGained 8 by hero brace: base 4, footing 4"});
    CHECK(lastPlayed({"war_cry", "tremble", "lower_guard", "brace"}) ==
          Texts{"GuardGained 4 by hero brace: base 4"});
    CHECK(lastPlayed({"stance", "crouch"}) ==
          Texts{"GuardGained 2 by hero crouch: base 0, footing 2"});
    CHECK(lastPlayed({"crouch"}).empty());

    // Each time is a Guard of its own, and the giver's Footing counts on
    // whoever it lands
    CHECK(lastPlayed({"stance", "layered_guard"}) ==
          Texts{"GuardGained 4 by hero layered_guard: base 2, footing 2",
                "GuardGained 4 by hero layered_guard: base 2, footing 2"});
    CHECK(lastPlayed({"stance", "shield_enemy"}) ==
          Texts{"GuardGained @0 8 by hero shield_enemy: base 6, footing 2"});

    // An enemy's: the Warden's Wall of 6, with the 2 Footing it starts with
    const Catalog catalog = chapter14Catalog();
    Fight warden(catalog, setupWith(copies("brace", 10), {"warden"}));
    CHECK(explainedTexts(endOfTurn(warden)) ==
          Texts{"GuardGained @0 8 by @0 wall: base 6, footing 2"});
}

TEST_CASE("A Bleed's one part is its Bleed, whatever changes a hit")
{
    // The dummy has 4 Bleed and is Exposed, the hero has 2 Might and Night
    // Eyes in play, and it's dark. Its Bleed is still only its 4
    const Catalog catalog = chapter14Catalog();
    FightSetup setup = setupWith(
        {"open_wound", "expose", "war_cry", "night_eyes", "brace"},
        {"dummy"});
    setup.light = 0;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const std::vector<Event> bled = endOfTurn(fight);
    CHECK(explainedTexts(bled) == Texts{"Damaged @0 4 by @0: bleed 4"});
    CHECK(eventsOf(bled, EventKind::Damaged).at(0).parts ==
          std::vector<Part>{Part{PartKind::Status, 4, Status::Bleed}});
    checkEventsAddUp(fight, setup);

    // The hero's, Exposed in the Dark, with Guard it doesn't touch, is its
    // 3, and then, halved, its 1
    FightSetup hero = setupWith({"open_vein", "lower_guard", "brace"},
                                {"dummy"});
    hero.light = 0;
    Fight bleeding(catalog, hero);
    for (int play = 0; play < 3; ++play)
    {
        REQUIRE(bleeding.apply(Choice::play(0, NO_TARGET)));
    }
    CHECK(explainedTexts(endOfTurn(bleeding)) ==
          Texts{"Damaged 3 by hero: bleed 3"});
    CHECK(explainedTexts(endOfTurn(bleeding)) ==
          Texts{"Damaged 1 by hero: bleed 1"});
    checkEventsAddUp(bleeding, hero);
}

TEST_CASE("A hit's parts are all it dealt, before Guard and the health left")
{
    // The Crawler's 6 into a Brace's 4 Guard
    const Catalog catalog = chapter14Catalog();
    Fight braced(catalog, setupWith(copies("brace", 10), {"pale_crawler"}));
    REQUIRE(braced.apply(Choice::play(0, NO_TARGET)));
    CHECK(explainedTexts(endOfTurn(braced)) ==
          Texts{"Damaged 2 blocked 4 by @0 bite: base 6"});

    // A Heavy Hit's 9 at the husk, which has 3 health. With 2 Might, its 11
    // at the husk with 6 Guard: 6 blocked and 3 lost
    const FightSetup husk =
        setupWith({"war_cry", "shield_enemy", "heavy_hit", "brace"},
                  {"husk"});
    Fight overkill(catalog, husk);
    REQUIRE(overkill.apply(Choice::play(2, 0)));
    CHECK(explainedTexts(overkill.events()) ==
          Texts{"Damaged @0 3 by hero heavy_hit: base 9"});
    Fight guarded(catalog, husk);
    REQUIRE(guarded.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(guarded.apply(Choice::play(0, 0)));
    CHECK(explainedTexts(choose(guarded, Choice::play(0, 0))) ==
          Texts{"Damaged @0 3 blocked 6 by hero heavy_hit: base 9, might 2"});
    CHECK(guarded.state().won);
    checkEventsAddUp(guarded, husk);

    // The Crawler's 6 at the hero with 5 health and the Lucky Carabiner,
    // which keeps the hero at 1
    FightSetup lucky =
        setupWithFinds(copies("brace", 10), {"pale_crawler"},
                       {"lucky_carabiner"});
    lucky.health = 5;
    Fight saved(catalog, lucky);
    const std::vector<Event> bitten = endOfTurn(saved);
    CHECK(explainedTexts(bitten) == Texts{"Damaged 4 by @0 bite: base 6"});
    CHECK(eventsOf(bitten, EventKind::FindBroke).size() == 1);
    CHECK(saved.state().health == 1);
    checkEventsAddUp(saved, lucky);
}

TEST_CASE("Each hit's parts are counted as it lands")
{
    // Double Hit's two hits of 3 each have the hero's Might and the dummy's
    // Exposed, and Build Up's second hit has the Might its effect gave
    // between them
    CHECK(lastPlayed({"war_cry", "expose", "double_hit"}) ==
          Texts{"Damaged @0 7 by hero double_hit: base 3, might 2, exposed 2",
                "Damaged @0 7 by hero double_hit: base 3, might 2, "
                "exposed 2"});
    CHECK(lastPlayed({"build_up"}) ==
          Texts{"Damaged @0 3 by hero build_up: base 3",
                "Damaged @0 5 by hero build_up: base 3, might 2"});
}
