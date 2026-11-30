// Chapter 11's tests of what a hit comes to, with everyone's statuses, the
// Dark's extra damage and the perks counted, and of what an intention's
// number counts. The statuses' own timing is in Chapter11StatusTests.cpp
#include <optional>  // std::nullopt, for what an intention leaves out
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, events and cases
#include "doctest/doctest.h"
#include "Chapter11Helpers.h"

using namespace rules;
using Texts = std::vector<std::string>;

// Ends the turn, and gives back the events up to the next turn's start
static std::vector<Event> endOfTurn(Fight& fight)
{
    return splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
        .first;
}

// Plays these cards, which cost nothing, at the dummy if they need a target,
// and then the hit, at the dummy, and gives back the hit's damage. The Light
// is the one given
static int hitAfter(const std::vector<std::string>& first,
                    const std::string& hit, int light = 6)
{
    const Catalog catalog = chapter11Catalog();
    std::vector<std::string> deck = first;
    deck.push_back(hit);
    deck.push_back("brace");
    FightSetup setup = setupWith(deck, {"dummy"});
    setup.light = light;
    Fight fight(catalog, setup);
    for (const std::string& id : first)
    {
        const bool aimed = needsTarget(*catalog.findCard(id));
        REQUIRE(fight.apply(Choice::play(0, aimed ? 0 : NO_TARGET)));
    }
    const std::vector<Event> hits =
        eventsOf(choose(fight, Choice::play(0, 0)), EventKind::Damaged);
    REQUIRE(hits.size() == 1);
    CHECK(hits[0].blocked == 0);
    return hits[0].amount;
}

TEST_CASE("A hit adds up Might, Shaken and Exposed, then never goes below 0")
{
    // What's played first, the hit, and what it deals the dummy. War Cry
    // gives the hero 2 Might, Tremble shakes the hero, and Expose exposes
    // the dummy. Pick Swing deals 5, Poke 1 and Tap 0
    struct Case
    {
        std::vector<std::string> first;
        std::string hit;
        int dealt;
    };
    const std::vector<Case> cases = {
        {{}, "pick_swing", 5},
        {{"war_cry"}, "pick_swing", 7},
        {{"war_cry", "war_cry"}, "pick_swing", 9},
        {{"tremble"}, "pick_swing", 3},
        {{"expose"}, "pick_swing", 7},
        {{"war_cry", "tremble"}, "pick_swing", 5},
        {{"tremble", "expose"}, "pick_swing", 5},
        {{"war_cry", "tremble", "expose"}, "pick_swing", 7},

        // Shaken and Exposed are the same whatever their points
        {{"tremble", "tremble"}, "pick_swing", 3},
        {{"expose", "expose"}, "pick_swing", 7},

        // It's all added up first: 1 - 2 is 0, but 1 - 2 + 2 is 1
        {{"tremble"}, "poke", 0},
        {{"tremble", "expose"}, "poke", 1},
        {{"war_cry"}, "tap", 2},
        {{"tremble"}, "tap", 0},
        {{"expose"}, "tap", 2}};
    for (const Case& one : cases)
    {
        CAPTURE(one.hit);
        CAPTURE(one.first.size());
        CHECK(hitAfter(one.first, one.hit) == one.dealt);
    }
}

TEST_CASE("Each time of a Damage effect is a hit of its own")
{
    const Catalog catalog = chapter11Catalog();
    Fight fight(catalog,
                setupWith({"war_cry", "expose", "double_hit", "brace", "brace"},
                          {"dummy"}));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(amountsOf(choose(fight, Choice::play(0, 0)), EventKind::Damaged) ==
          std::vector<int>{7, 7});
    CHECK(fight.state().enemies[0].health == 6);
}

TEST_CASE("In the Dark, each hit an enemy makes on the hero deals 2 more")
{
    // From Light 1, the Crawler bites for 6 in the Dim, and the lamp burns
    // down to the Dark, where it bites for 8
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWith(copies("brace", 15), {"pale_crawler"});
    setup.light = 1;
    Fight fight(catalog, setup);
    CHECK(amountsOf(endOfTurn(fight), EventKind::Damaged) ==
          std::vector<int>{6});
    CHECK(fight.state().light == 0);
    CHECK(amountsOf(endOfTurn(fight), EventKind::Damaged) ==
          std::vector<int>{8});
    checkEventsAddUp(fight, setup);

    // Guard takes the 8 like any other
    setup.light = 0;
    Fight braced(catalog, setup);
    REQUIRE(braced.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(endOfTurn(braced), {EventKind::Damaged}) ==
          Texts{"Damaged 4 blocked 4"});

    // It's added to everything else: the Rager's 5, its 3 Might, and 2 for
    // the hero the Marker has just exposed
    FightSetup both = setupWith({}, {"marker", "rager"});
    both.light = 0;
    Fight rager(catalog, both);
    CHECK(amountsOf(endOfTurn(rager), EventKind::Damaged) ==
          std::vector<int>{12});
}

TEST_CASE("The Dark's extra damage is only for enemies' hits on the hero")
{
    // In the Dark, the hero's Pick Swing deals 5, and Backfire 10 to the
    // hero
    const Catalog catalog = chapter11Catalog();
    CHECK(hitAfter({}, "pick_swing", 0) == 5);
    FightSetup setup = setupWith({"backfire", "brace"}, {"dummy"});
    setup.light = 0;
    Fight fight(catalog, setup);
    CHECK(amountsOf(choose(fight, Choice::play(0, NO_TARGET)),
                    EventKind::Damaged) == std::vector<int>{10});

    // The Burster's Burst deals 4 to every enemy, itself too, and then 4 to
    // the hero, which is the only one with 2 more
    FightSetup burst = setupWith({}, {"burster", "dummy"});
    burst.light = 0;
    Fight burster(catalog, burst);
    CHECK(eventTexts(endOfTurn(burster), {EventKind::Damaged}) ==
          Texts{"Damaged @0 4", "Damaged @1 4", "Damaged 6"});
}

TEST_CASE("Night Eyes keeps the Dark's damage off, and makes the hero's 2 more")
{
    // In the Dark, with Night Eyes in play, Pick Swing deals 7, Backfire 12
    // to the hero, and the Crawler's Bite only its own 6
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWith(
        {"night_eyes", "pick_swing", "backfire", "brace", "brace"},
        {"pale_crawler"});
    setup.light = 0;
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played night_eyes#0", "StaminaChanged -2",
                "PutInPlay night_eyes#0"});
    CHECK(amountsOf(choose(fight, Choice::play(0, 0)), EventKind::Damaged) ==
          std::vector<int>{7});
    CHECK(amountsOf(choose(fight, Choice::play(0, NO_TARGET)),
                    EventKind::Damaged) == std::vector<int>{12});
    CHECK(eventTexts(endOfTurn(fight), {EventKind::Damaged}) ==
          Texts{"Damaged 2 blocked 4"});
    CHECK(fight.state().health == 36);
    checkEventsAddUp(fight, setup);

    // Only once it's in play, and not in the hand
    FightSetup inHand = setupWith({"pick_swing", "night_eyes", "brace"},
                                  {"pale_crawler"});
    inHand.light = 0;
    Fight held(catalog, inHand);
    CHECK(amountsOf(choose(held, Choice::play(0, 0)), EventKind::Damaged) ==
          std::vector<int>{5});

    // and only in the Dark
    FightSetup dim = setupWith(
        {"night_eyes", "pick_swing", "brace", "brace", "brace"},
        {"pale_crawler"});
    dim.light = 1;
    Fight inDim(catalog, dim);
    REQUIRE(inDim.apply(Choice::play(0, NO_TARGET)));
    CHECK(amountsOf(choose(inDim, Choice::play(0, 0)), EventKind::Damaged) ==
          std::vector<int>{5});
}

TEST_CASE("DarkHitsHarder perks add up, and with everything else")
{
    // Douse puts the lamp out, and gives the Stamina for two Night Eyes:
    // 5 and 2 and 2. The Dark Charm, a find, adds its 1
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWithFinds(
        {"night_eyes", "douse", "night_eyes", "pick_swing", "brace"},
        {"dummy"}, {"dark_charm"});
    setup.light = 1;
    Fight fight(catalog, setup);
    for (int play = 0; play < 3; ++play)
    {
        REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    }
    CHECK(fight.state().light == 0);
    CHECK(amountsOf(choose(fight, Choice::play(0, 0)), EventKind::Damaged) ==
          std::vector<int>{10});

    // The Dark Charm alone, and with Might, Shaken and Exposed: 5 + 1, and
    // then 5 + 2 - 2 + 2 + 1
    const std::vector<std::string> finds = {"dark_charm"};
    FightSetup alone = setupWithFinds({"pick_swing", "brace"}, {"dummy"},
                                      finds);
    alone.light = 0;
    Fight charm(catalog, alone);
    CHECK(amountsOf(choose(charm, Choice::play(0, 0)), EventKind::Damaged) ==
          std::vector<int>{6});
    FightSetup all = setupWithFinds(
        {"war_cry", "tremble", "expose", "pick_swing", "brace"}, {"dummy"},
        finds);
    all.light = 0;
    Fight counted(catalog, all);
    REQUIRE(counted.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(counted.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(counted.apply(Choice::play(0, 0)));
    CHECK(amountsOf(choose(counted, Choice::play(0, 0)), EventKind::Damaged) ==
          std::vector<int>{8});
}

TEST_CASE("Bleed isn't a hit, so nothing that changes a hit changes it")
{
    // The dummy has 4 Bleed and is Exposed, the hero has 2 Might and Night
    // Eyes in play, and it's dark. It still loses only its 4
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWith(
        {"open_wound", "expose", "war_cry", "night_eyes", "brace"},
        {"dummy"});
    setup.light = 0;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(endOfTurn(fight), {EventKind::Damaged}) ==
          Texts{"Damaged @0 4"});

    // and the hero, Exposed in the Dark, loses only its 3
    FightSetup hero = setupWith({"open_vein", "lower_guard", "brace"},
                                {"dummy"});
    hero.light = 0;
    Fight bleeding(catalog, hero);
    REQUIRE(bleeding.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(bleeding.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(endOfTurn(bleeding), {EventKind::Damaged}) ==
          Texts{"Damaged 3"});
}

TEST_CASE("An intention's number counts the attacker's Might and Shaken")
{
    // The Rager gains 3 Might as the fight starts, so its Slam of 5 shows 8.
    // From Chapter 14, an intention has the parts of its number too, which
    // Chapter14IntentionTests.cpp tests, and which are given here as well
    const Catalog catalog = chapter11Catalog();
    FightSetup setup =
        setupWith({"rattle", "lower_guard", "brace"}, {"rager"});
    setup.light = 10;
    Fight fight(catalog, setup);
    const Part slam = basePart(5);
    const Part might = statusPart(Status::Might, 3);
    CHECK(fight.seenIntention(0) == Intention{.kind = MoveKind::Attack,
                                              .amount = 8,
                                              .parts = {slam, might},
                                              .move = "slam"});

    // Rattled, it shows 6. With the hero Exposed too, it shows 8 again, as
    // a hit on the hero would come to now
    const Part shaken = statusPart(Status::Shaken, -2);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.seenIntention(0) == Intention{.kind = MoveKind::Attack,
                                              .amount = 6,
                                              .parts = {slam, might, shaken},
                                              .move = "slam"});
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack,
                    .amount = 8,
                    .parts = {slam, might, shaken,
                              statusPart(Status::Exposed, 2)},
                    .move = "slam"});
    CHECK(fight.view().enemies[0].intention == fight.seenIntention(0));

    // But what comes before the hit isn't foreseen: the hero's Exposed
    // drops as the hero's turn ends, so the Slam deals 6
    CHECK(amountsOf(endOfTurn(fight), EventKind::Damaged) ==
          std::vector<int>{6});

    // It never goes below 0: the Glowworm's Nibble of 1, Rattled, which a
    // Floor part brings up to 0
    Fight glowworm(catalog, setupWith({"rattle", "brace"}, {"glowworm"}));
    REQUIRE(glowworm.apply(Choice::play(0, 0)));
    CHECK(glowworm.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack,
                    .amount = 0,
                    .parts = {basePart(1), shaken, floorPart(1)},
                    .move = "nibble"});

    // A Guard move counts the enemy's Footing, and nothing else: the
    // Warden's Wall of 6 shows 8, the hero's Exposed or not
    const Intention wall{.kind = MoveKind::Guard,
                         .amount = 8,
                         .parts = {basePart(6),
                                   statusPart(Status::Footing, 2)},
                         .move = "wall"};
    Fight warden(catalog, setupWith({"lower_guard", "brace"}, {"warden"}));
    CHECK(warden.seenIntention(0) == wall);
    REQUIRE(warden.apply(Choice::play(0, NO_TARGET)));
    CHECK(warden.seenIntention(0) == wall);
}

TEST_CASE("An intention's number goes by the conditions that hold now")
{
    // The Eel's Lunge deals 4 out of the Dark, and 9 in it. The Bright shows
    // 4, and so does the Dim with the Lantern Lens in play. The Dark shows
    // nothing of it, but that the Eel moves, from Chapter 12, and there the
    // Lunge deals 9 and 2 more
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWith({"lantern_lens", "brace"}, {"eel"});
    setup.light = 6;
    Fight bright(catalog, setup);
    const Intention lunge{.kind = MoveKind::Attack,
                          .amount = 4,
                          .move = "lunge"};
    CHECK(bright.seenIntention(0) == lunge);
    CHECK(amountsOf(endOfTurn(bright), EventKind::Damaged) ==
          std::vector<int>{4});

    setup.light = 2;
    Fight dim(catalog, setup);
    CHECK(dim.seenIntention(0) == Intention{MoveKind::Attack, std::nullopt});
    REQUIRE(dim.apply(Choice::play(0, NO_TARGET)));
    CHECK(dim.seenIntention(0) == lunge);

    setup.light = 0;
    Fight dark(catalog, setup);
    REQUIRE(dark.apply(Choice::play(0, NO_TARGET)));
    CHECK(dark.seenIntention(0) == Intention{.acts = true});
    CHECK(amountsOf(endOfTurn(dark), EventKind::Damaged) ==
          std::vector<int>{11});
}

TEST_CASE("An intention doesn't foresee what its own move changes first")
{
    // At Light 1, the Lantern Lens shows the moth's Dive in full: 4. But the
    // Dive takes the Light to 0 before it bites, so it bites for 6
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWith({"lantern_lens", "brace"}, {"moth"});
    setup.light = 1;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 4, .move = "dive"});
    CHECK(eventTexts(endOfTurn(fight),
                     {EventKind::LightChanged, EventKind::Damaged}) ==
          Texts{"LightChanged -1", "Damaged 6"});
}
