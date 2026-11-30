// Chapter 14's tests of an intention's parts: its number's, counted as a
// hit's or a Guard's are, as things are now, shown where the number is, at
// each Light, and the same parts its hit then comes with. And of the move it
// names, which shows where the lamp shows the move in full
#include <optional>  // std::nullopt, for what an intention leaves out
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, parts and events
#include "doctest/doctest.h"
#include "Chapter14Helpers.h"

using namespace rules;
using Parts = std::vector<Part>;
using Plans = std::vector<std::string>;
using Texts = std::vector<std::string>;

// Ends the turn, and gives back the events up to the next turn's start
static std::vector<Event> endOfTurn(Fight& fight)
{
    return splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
        .first;
}

TEST_CASE("An intention's parts default to one Base part of its number")
{
    CHECK(Intention{MoveKind::Attack, 6}.parts == Parts{basePart(6)});
    CHECK(Intention{MoveKind::Attack, 6, 2}.parts == Parts{basePart(6)});
    CHECK(Intention{MoveKind::Guard, 14}.parts == Parts{basePart(14)});
    CHECK(Intention{MoveKind::Attack, 0}.parts == Parts{basePart(0)});
    CHECK(Intention{MoveKind::Attack, std::nullopt}.parts.empty());
    CHECK(Intention{MoveKind::Trick, std::nullopt}.parts.empty());
    CHECK(Intention{.acts = true}.parts.empty());
    CHECK(Intention{}.parts.empty());

    // and they count when intentions are compared, so a Swoop of 3 with 2
    // Might isn't a plain 5, though both land once and act
    const Intention swoop{.kind = MoveKind::Attack,
                          .amount = 5,
                          .parts = {basePart(3),
                                    statusPart(Status::Might, 2)}};
    CHECK(swoop.hits == 1);
    CHECK(swoop.acts);
    CHECK(swoop != Intention{MoveKind::Attack, 5});
}

TEST_CASE("An intention's parts are its number's, counted as a hit's are")
{
    // The Crawler's Bite is all its own
    const Catalog catalog = chapter14Catalog();
    Fight crawler(catalog, setupWith(copies("brace", 10), {"pale_crawler"}));
    CHECK(crawler.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 6, .move = "bite"});
    CHECK(crawler.seenIntention(0).parts == Parts{basePart(6)});

    // The Rager's Slam of 5 has its 3 Might, then the Shaken it's given, and
    // then the hero's Exposed
    FightSetup setup =
        setupWith({"rattle", "lower_guard", "brace"}, {"rager"});
    setup.light = 10;
    Fight rager(catalog, setup);
    CHECK(rager.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack,
                    .amount = 8,
                    .parts = {basePart(5), statusPart(Status::Might, 3)},
                    .move = "slam"});
    REQUIRE(rager.apply(Choice::play(0, 0)));
    CHECK(rager.seenIntention(0).amount == 6);
    CHECK(rager.seenIntention(0).parts ==
          Parts{basePart(5), statusPart(Status::Might, 3),
                statusPart(Status::Shaken, -2)});
    REQUIRE(rager.apply(Choice::play(0, NO_TARGET)));
    CHECK(rager.seenIntention(0).amount == 8);
    CHECK(rager.seenIntention(0).parts ==
          Parts{basePart(5), statusPart(Status::Might, 3),
                statusPart(Status::Shaken, -2),
                statusPart(Status::Exposed, 2)});
    CHECK(rager.view().enemies[0].intention == rager.seenIntention(0));

    // Rattled, the Glowworm's Nibble of 1 shows 0, with a Floor part
    Fight glowworm(catalog, setupWith({"rattle", "brace"}, {"glowworm"}));
    REQUIRE(glowworm.apply(Choice::play(0, 0)));
    CHECK(glowworm.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack,
                    .amount = 0,
                    .parts = {basePart(1), statusPart(Status::Shaken, -2),
                              floorPart(1)},
                    .move = "nibble"});

    // A Guard move's are its own and the enemy's Footing: the Warden's Wall
    // of 6 and its 2 Footing, the hero's Exposed or not
    const Intention wall{.kind = MoveKind::Guard,
                         .amount = 8,
                         .parts = {basePart(6),
                                   statusPart(Status::Footing, 2)},
                         .move = "wall"};
    Fight warden(catalog, setupWith({"lower_guard", "brace"}, {"warden"}));
    CHECK(warden.seenIntention(0) == wall);
    REQUIRE(warden.apply(Choice::play(0, NO_TARGET)));
    CHECK(warden.seenIntention(0) == wall);

    // and the Crawler's Hunker, on the third turn, is all its own
    endTurns(crawler, 2);
    CHECK(crawler.seenIntention(0) ==
          Intention{.kind = MoveKind::Guard, .amount = 8, .move = "hunker"});
    CHECK(crawler.seenIntention(0).parts == Parts{basePart(8)});
}

TEST_CASE("An intention's parts show where its number does, at each Light")
{
    // The Rager's Slam: in full in the Bright, and with the Canary Cage in
    // the Dim too. Otherwise only its kind in the Dim, and nothing in the
    // Dark, where it has no parts, since nothing shows
    const Catalog catalog = chapter14Catalog();
    const Intention full{.kind = MoveKind::Attack,
                         .amount = 8,
                         .parts = {basePart(5), statusPart(Status::Might, 3)},
                         .move = "slam"};
    const Intention kindOnly{MoveKind::Attack, std::nullopt};
    const Intention hidden{.acts = true};
    for (int light = 0; light <= MAX_LIGHT; ++light)
    {
        CAPTURE(light);
        FightSetup setup = setupWithFinds(copies("brace", 10), {"rager"}, {});
        setup.light = light;
        const Intention expected = light >= BRIGHT_LIGHT ? full
                                   : light > 0           ? kindOnly
                                                         : hidden;
        Fight fight(catalog, setup);
        CHECK(fight.seenIntention(0) == expected);
        CHECK(fight.view().enemies[0].intention == expected);

        setup.finds = {"canary_cage"};
        CHECK(Fight(catalog, setup).seenIntention(0) ==
              (light > 0 ? full : hidden));
    }

    // A Trick has none, and nor has an enemy that won't move: the moth's
    // Dust, on the second turn, and the dummy beside it
    Fight moth(catalog, setupWith(copies("brace", 10), {"moth", "dummy"}));
    CHECK(moth.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 4, .move = "dive"});
    REQUIRE(moth.apply(Choice::endTurn()));
    CHECK(moth.seenIntention(0) ==
          Intention{.kind = MoveKind::Trick, .move = "dust"});
    CHECK(moth.seenIntention(0).parts.empty());
    CHECK(moth.seenIntention(1) == Intention{});
    checkIntentionParts(moth);
}

TEST_CASE("An intention's parts are the parts its hit then comes with")
{
    // Two Pick Swings kill the left Drip Bat, and the right one's frenzy
    // gives it 2 Might. Its Swoop shows Swoop's 3 and the Might's 2, and
    // deals them
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup =
        setupWith(copies("pick_swing", 10), {"drip_bat", "drip_bat"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const Intention seen = fight.seenIntention(1);
    CHECK(seen == Intention{.kind = MoveKind::Attack,
                            .amount = 5,
                            .parts = {basePart(3),
                                      statusPart(Status::Might, 2)},
                            .move = "swoop"});
    const std::vector<Event> hits =
        eventsOf(endOfTurn(fight), EventKind::Damaged);
    REQUIRE(hits.size() == 1);
    CHECK(explainedText(hits[0]) == "Damaged 5 by @1 swoop: base 3, might 2");
    CHECK(hits[0].parts == seen.parts);
    checkEventsAddUp(fight, setup);

    // From seed 42, the Tunnel Worm lashes first: one hit's parts, which
    // land twice
    FightSetup worm =
        setupWithFinds(copies("brace", 10), {"tunnel_worm"}, {});
    worm.seed = 42;
    Fight lashing(catalog, worm);
    REQUIRE(plansOf(lashing) == Plans{"lash"});
    CHECK(lashing.seenIntention(0) == Intention{.kind = MoveKind::Attack,
                                                .amount = 6,
                                                .hits = 2,
                                                .move = "lash"});
    CHECK(lashing.seenIntention(0).parts == Parts{basePart(6)});
    CHECK(explainedTexts(endOfTurn(lashing)) ==
          Texts{"Damaged 6 by @0 lash: base 6",
                "Damaged 6 by @0 lash: base 6"});
}

TEST_CASE("An intention names its move where the lamp shows it in full")
{
    // It names none unless it's given one, and the move counts when
    // intentions are compared
    CHECK(Intention{}.move.empty());
    CHECK(Intention{MoveKind::Attack, 6}.move.empty());
    CHECK(Intention{.kind = MoveKind::Attack, .amount = 6, .move = "bite"} !=
          Intention{MoveKind::Attack, 6});

    // In the Bright, the Crawler's moves turn by turn, each the id of one of
    // its moves in the catalog, which says what it's called
    const Catalog catalog = chapter14Catalog();
    FightSetup setup = setupWith(copies("brace", 10), {"pale_crawler"});
    setup.light = 10;
    Fight fight(catalog, setup);
    Plans named;
    for (int turn = 0; turn < 3; ++turn)
    {
        named.push_back(fight.seenIntention(0).move);
        CHECK(fight.view().enemies[0].intention.move == named.back());
        REQUIRE(fight.apply(Choice::endTurn()));
    }
    CHECK(named == Plans{"bite", "bite", "hunker"});
    const EnemyDef* crawler = catalog.findEnemy("pale_crawler");
    REQUIRE(crawler != nullptr);
    REQUIRE(crawler->findMove(named[2]) != nullptr);
    CHECK(crawler->findMove(named[2])->name == "Hunker");

    // In the Bright, and in the Dim with the Canary Cage, as the number
    // shows. Never in the Dim without it, or in the Dark, since the name
    // would give the move away
    for (int light = 0; light <= MAX_LIGHT; ++light)
    {
        CAPTURE(light);
        FightSetup lit = setupWith(copies("brace", 10), {"pale_crawler"});
        lit.light = light;
        CHECK(Fight(catalog, lit).seenIntention(0).move ==
              (light >= BRIGHT_LIGHT ? "bite" : ""));
        lit.finds = {"canary_cage"};
        CHECK(Fight(catalog, lit).seenIntention(0).move ==
              (light > 0 ? "bite" : ""));
    }

    // A chance's pick: the Tunnel Worm's Lash from seed 42, and its Crush
    // from seed 0. A Trick, which has no number, is named too, as the moth's
    // Dust is, and an enemy that won't move, as the dummy won't, names none
    FightSetup worm = setupWith(copies("brace", 10), {"tunnel_worm"});
    worm.seed = 42;
    CHECK(Fight(catalog, worm).seenIntention(0).move == "lash");
    worm.seed = 0;
    CHECK(Fight(catalog, worm).seenIntention(0).move == "crush");
    Fight moth(catalog, setupWith(copies("brace", 10), {"moth", "dummy"}));
    REQUIRE(moth.apply(Choice::endTurn()));
    CHECK(moth.seenIntention(0).move == "dust");
    CHECK(moth.seenIntention(1).move.empty());
}
