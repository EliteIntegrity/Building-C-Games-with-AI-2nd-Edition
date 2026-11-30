// Chapter 11's tests of the real data's new things: the design's first eight
// finds, exactly, and in fights; the Drip Bats' frenzy; and a record of a
// fight with finds and Gear, which replays to the same hash
#include <optional>  // std::nullopt, for what an intention leaves out
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, events and finds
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

// The events of a fight's start, up to its first turn
static Texts startOf(const Fight& fight)
{
    return eventTexts(splitAt(fight.events(), EventKind::TurnStarted).first);
}

TEST_CASE("The first eight finds are the design's")
{
    // Each one's name and text, and its triggers and perks, as the data's
    // helpers write them
    struct Expected
    {
        std::string id;
        std::string name;
        std::string text;
        std::string triggers;
        std::string perks;
    };
    const std::vector<Expected> finds = {
        {"spare_wick", "Spare Wick", "Start each fight with 2 more Light",
         "fight_start: change_light 2 x1 at self", ""},
        {"canary_cage", "Canary Cage",
         "In the Dim, intentions still show in full", "",
         "see_intentions_in_dim"},
        {"old_helmet", "Old Helmet", "Start each fight with 6 Guard",
         "fight_start: guard 6 x1 at self", ""},
        {"climbing_gloves", "Climbing Gloves", "Start each fight with 1 Might",
         "fight_start: apply_status 1 x1 at self might", ""},
        {"glowstone", "Glowstone",
         "Whenever the Light drops to 3, gain 5 Guard",
         "light_fell: guard 5 x1 at self if light_is 3", ""},
        {"water_flask", "Water Flask", "Heal 4 health after each fight",
         "fight_end: heal 4 x1 at self", ""},
        {"lucky_carabiner", "Lucky Carabiner",
         "Once per run, survive a killing blow with 1 health; then it breaks",
         "", "survive_once"},
        {"brass_compass", "Brass Compass", "The map shows 2 more levels ahead",
         "", "map_sight 2"}};
    const Catalog catalog = starterCatalog();
    for (const Expected& expected : finds)
    {
        CAPTURE(expected.id);
        const FindDef* find = catalog.findFind(expected.id);
        REQUIRE(find != nullptr);
        CHECK(find->id == expected.id);
        CHECK(find->name == expected.name);
        CHECK(find->text == expected.text);
        CHECK(triggersText(find->triggers) == expected.triggers);
        CHECK(perksText(find->perks) == expected.perks);
    }
    CHECK(catalog.findFind("no_such_find") == nullptr);
    CHECK(catalog.findFind("pick_swing") == nullptr);
}

TEST_CASE("checkSetup() names a find the catalog doesn't have")
{
    const Catalog catalog = chapter11Catalog();
    CHECK(checkSetup(catalog, setupWithFinds({"brace"}, {"dummy"},
                                             {"old_helmet", "old_helmet"}))
              .empty());
    CHECK_FALSE(checkSetup(catalog, setupWithFinds({"brace"}, {"dummy"},
                                                   {"no_such_find"}))
                    .empty());
    CHECK_FALSE(checkSetup(catalog, setupWithFinds({"brace"}, {"dummy"},
                                                   {"brace"}))
                    .empty());
}

TEST_CASE("Spare Wick starts each fight with 2 more Light")
{
    const Catalog catalog = starterCatalog();
    const std::vector<std::string> spare = {"spare_wick"};
    Fight fight(catalog,
                setupWithFinds(copies("brace", 10), {"pale_crawler"}, spare));
    CHECK(startOf(fight) ==
          Texts{"FightStarted", "FindWoke 0", "LightChanged 2"});
    CHECK(fight.state().light == 8);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().light == 7);

    // The Light still stops at MAX_LIGHT
    FightSetup high =
        setupWithFinds(copies("brace", 10), {"pale_crawler"}, spare);
    high.light = 9;
    CHECK(startOf(Fight(catalog, high)) ==
          Texts{"FightStarted", "FindWoke 0", "LightChanged 1"});
    high.light = MAX_LIGHT;
    CHECK(startOf(Fight(catalog, high)) ==
          Texts{"FightStarted", "FindWoke 0"});

    // From Light 1 it brings the Light to 3, but that's a rise, not a fall,
    // so the Glowstone doesn't wake, and the Crawler's Bite meets no Guard
    FightSetup low = setupWithFinds(copies("brace", 10), {"pale_crawler"},
                                    {"spare_wick", "glowstone"});
    low.light = 1;
    Fight lit(catalog, low);
    CHECK(startOf(lit) ==
          Texts{"FightStarted", "FindWoke 0", "LightChanged 2"});
    CHECK(eventTexts(endOfTurn(lit), {EventKind::Damaged}) ==
          Texts{"Damaged 6"});
}

TEST_CASE("Canary Cage shows intentions in full in the Dim")
{
    const Catalog catalog = chapter11Catalog();
    for (int light = 0; light <= MAX_LIGHT; ++light)
    {
        CAPTURE(light);
        FightSetup setup =
            setupWithFinds({}, {"pale_crawler"}, {"canary_cage"});
        setup.light = light;
        Fight fight(catalog, setup);
        // The Dark shows only that the Crawler moves, from Chapter 12, and in
        // full means with the move's id, from Chapter 14
        const Intention expected =
            light == 0 ? Intention{.acts = true}
                       : Intention{.kind = MoveKind::Attack,
                                   .amount = 6,
                                   .move = "bite"};
        CHECK(fight.seenIntention(0) == expected);
        CHECK(fight.view().enemies[0].intention == expected);

        // The lamp's own visibility doesn't change
        setup.finds.clear();
        CHECK(Fight(catalog, setup).visibility() == fight.visibility());
    }

    // and in full means with the statuses counted: the Rager's 3 Might, and
    // from Chapter 14, the parts its 8 is made of
    FightSetup rager = setupWithFinds({}, {"rager"}, {"canary_cage"});
    rager.light = 2;
    CHECK(Fight(catalog, rager).seenIntention(0) ==
          Intention{.kind = MoveKind::Attack,
                    .amount = 8,
                    .parts = {basePart(5), statusPart(Status::Might, 3)},
                    .move = "slam"});
    rager.finds.clear();
    CHECK(Fight(catalog, rager).seenIntention(0) ==
          Intention{MoveKind::Attack, std::nullopt});
}

TEST_CASE("Old Helmet starts each fight with 6 Guard, and finds go in order")
{
    // The Hobnail Boots' 2 Footing counts for the Helmet's Guard only when
    // the Boots come first
    const Catalog catalog = chapter11Catalog();
    Fight helmet(catalog, setupWithFinds({}, {"dummy"}, {"old_helmet"}));
    CHECK(startOf(helmet) ==
          Texts{"FightStarted", "FindWoke 0", "GuardGained 6"});
    Fight booted(catalog, setupWithFinds({}, {"dummy"},
                                         {"hobnail_boots", "old_helmet"}));
    CHECK(eventTexts(booted.events(), {EventKind::GuardGained}) ==
          Texts{"GuardGained 8"});
    Fight after(catalog, setupWithFinds({}, {"dummy"},
                                        {"old_helmet", "hobnail_boots"}));
    CHECK(eventTexts(after.events(), {EventKind::GuardGained}) ==
          Texts{"GuardGained 6"});
}

TEST_CASE("Climbing Gloves start each fight with 1 Might")
{
    const Catalog catalog = chapter11Catalog();
    Fight fight(catalog, setupWithFinds({"pick_swing", "war_cry"}, {"dummy"},
                                        {"climbing_gloves"}));
    CHECK(startOf(fight) ==
          Texts{"FightStarted", "FindWoke 0", "StatusChanged might 1"});
    CHECK(amountsOf(choose(fight, Choice::play(0, 0)), EventKind::Damaged) ==
          std::vector<int>{6});
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.state().statuses == StatusPoints{.might = 3});
}

TEST_CASE("Glowstone gives 5 Guard whenever the Light falls to 3")
{
    // As the lamp burns down from 4 to 3, after the Guard the turn's start
    // took, so the 5 lasts the turn and takes the Crawler's next Bite
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWithFinds(copies("brace", 15), {"pale_crawler"},
                                      {"glowstone"});
    setup.light = 4;
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::endTurn()),
                     {EventKind::LightChanged, EventKind::FindWoke,
                      EventKind::GuardGained, EventKind::StaminaChanged}) ==
          Texts{"StaminaChanged -3", "LightChanged -1", "FindWoke 0",
                "GuardGained 5", "StaminaChanged 3"});
    CHECK(eventTexts(endOfTurn(fight), {EventKind::Damaged}) ==
          Texts{"Damaged 1 blocked 5"});

    // Not at 4, and not past 3 to 1
    FightSetup five = setup;
    five.light = 5;
    Fight burning(catalog, five);
    CHECK(eventsOf(choose(burning, Choice::endTurn()), EventKind::FindWoke)
              .empty());
    FightSetup gust = setupWithFinds({"gust", "snuff", "brace"}, {"dummy"},
                                     {"glowstone"});
    gust.light = 4;
    Fight past(catalog, gust);
    CHECK(eventsOf(choose(past, Choice::play(0, NO_TARGET)),
                   EventKind::FindWoke)
              .empty());
    CHECK(past.state().light == 1);

    // Snuff takes it from 5 to 3
    gust.light = 5;
    Fight snuffed(catalog, gust);
    REQUIRE(snuffed.apply(Choice::play(1, NO_TARGET)));
    CHECK(snuffed.state().guard == 5);

    // A rise to 3 isn't a fall: Trim the Wick from 2 doesn't wake it
    FightSetup rising = setupWithFinds({"trim_the_wick", "brace"}, {"dummy"},
                                       {"glowstone"});
    rising.light = 2;
    Fight trimmed(catalog, rising);
    CHECK(eventTexts(choose(trimmed, Choice::play(0, NO_TARGET)),
                     {EventKind::LightChanged, EventKind::FindWoke,
                      EventKind::GuardGained}) ==
          Texts{"LightChanged 1"});
    CHECK(trimmed.state().light == 3);
    CHECK(trimmed.state().guard == 0);

    // LightFell comes once LightChanged's triggers have acted: the Flicker
    // Charm's Guard, then the Glowstone's, though the Glowstone is first
    FightSetup both = setupWithFinds(copies("brace", 15), {"dummy"},
                                     {"glowstone", "flicker_charm"});
    both.light = 4;
    Fight flickering(catalog, both);
    CHECK(eventTexts(choose(flickering, Choice::endTurn()),
                     {EventKind::LightChanged, EventKind::FindWoke,
                      EventKind::GuardGained}) ==
          Texts{"LightChanged -1", "FindWoke 1", "GuardGained 1",
                "FindWoke 0", "GuardGained 5"});
}

TEST_CASE("Water Flask heals 4 once a fight is won, just before FightWon")
{
    const Catalog catalog = chapter11Catalog();
    for (const int health : {40, 48, 50})
    {
        CAPTURE(health);
        FightSetup setup = setupWithFinds({"pick_swing", "brace"}, {"husk"},
                                          {"water_flask"});
        setup.health = health;
        Fight fight(catalog, setup);
        Texts expected = {"Played @0 pick_swing#0", "StaminaChanged -1",
                          "Damaged @0 3", "Died @0", "Discarded pick_swing#0",
                          "FindWoke 0"};
        if (health < 50)
        {
            expected.push_back("Healed " + std::to_string(50 - health < 4
                                                              ? 50 - health
                                                              : 4));
        }
        expected.push_back("FightWon");
        CHECK(eventTexts(choose(fight, Choice::play(0, 0))) == expected);
        CHECK(fight.state().health == (health + 4 < 50 ? health + 4 : 50));
    }

    // Not when the fight is lost
    FightSetup lost = setupWithFinds({}, {"pale_crawler"}, {"water_flask"});
    lost.health = 6;
    Fight fallen(catalog, lost);
    REQUIRE(fallen.apply(Choice::endTurn()));
    CHECK(eventsOf(fallen.events(), EventKind::FindWoke).empty());
    CHECK(fallen.state().health == 0);
}

TEST_CASE("Lucky Carabiner keeps the hero at 1 health once, and then breaks")
{
    // The brute's Smash of 10 would take the hero's last 5. The hero keeps
    // 1, the Carabiner breaks, and the rest of the Smash goes on
    const Catalog catalog = chapter11Catalog();
    FightSetup setup =
        setupWithFinds({}, {"brute"}, {"lucky_carabiner", "scar_charm"});
    setup.health = 5;
    Fight fight(catalog, setup);
    CHECK(eventTexts(endOfTurn(fight)) ==
          Texts{"TurnEnded", "StaminaChanged -3", "EnemyMoved @0 0",
                "Damaged 4", "FindBroke 0", "FindWoke 1", "GuardGained 2",
                "GuardGained @0 5"});
    CHECK(fight.state().health == 1);
    CHECK(fight.state().finds ==
          std::vector<Find>{{"lucky_carabiner", true}, {"scar_charm", false}});
    CHECK(fight.view().finds == fight.state().finds);
    CHECK_FALSE(fight.state().over);

    // Broken, it saves no one
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().over);
    CHECK_FALSE(fight.state().won);
    checkEventsAddUp(fight, setup);

    // Two break one at a time. At 1 health, a hit that would take it loses
    // nothing, so the hero isn't hurt
    FightSetup two = setupWithFinds({}, {"pale_crawler"},
                                    {"lucky_carabiner", "lucky_carabiner"});
    two.health = 1;
    Fight lucky(catalog, two);
    CHECK(eventTexts(endOfTurn(lucky), {EventKind::Damaged,
                                        EventKind::FindBroke}) ==
          Texts{"Damaged 0", "FindBroke 0"});
    CHECK(eventTexts(endOfTurn(lucky), {EventKind::Damaged,
                                        EventKind::FindBroke}) ==
          Texts{"Damaged 0", "FindBroke 1"});
    CHECK(lucky.state().health == 1);

    // It saves the hero from a Bleed too, which still halves
    FightSetup bleed = setupWithFinds({"open_vein", "brace"}, {"dummy"},
                                      {"lucky_carabiner"});
    bleed.health = 2;
    Fight bleeding(catalog, bleed);
    REQUIRE(bleeding.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(endOfTurn(bleeding),
                     {EventKind::Damaged, EventKind::FindBroke,
                      EventKind::StatusChanged}) ==
          Texts{"Damaged 1", "FindBroke 0", "StatusChanged bleed -2"});
    CHECK(bleeding.state().health == 1);
}

TEST_CASE("Brass Compass does nothing in a fight")
{
    // The same fight with it and without it makes the same events
    const Catalog catalog = starterCatalog();
    FightSetup setup = firstFight();
    Fight without(catalog, setup);
    setup.finds = {"brass_compass"};
    Fight with(catalog, setup);
    playSimply(without);
    playSimply(with);
    CHECK(eventTexts(with.events()) == eventTexts(without.events()));
    CHECK(with.state().finds == std::vector<Find>{{"brass_compass", false}});
    CHECK(with.hash() != without.hash());
}

TEST_CASE("The Drip Bats' frenzy: when one dies, the other gains 2 Might")
{
    const Catalog catalog = starterCatalog();
    const EnemyDef* bat = catalog.findEnemy("drip_bat");
    REQUIRE(bat != nullptr);
    CHECK(triggersText(bat->triggers) ==
          "enemy_died: apply_status 2 x1 at self might");

    // Two Pick Swings kill the left one. The right one's Swoop shows 5, and
    // deals 5. From Chapter 14, its parts are the Swoop's 3 and the 2 Might
    const FightSetup setup =
        setupWith(copies("pick_swing", 10), {"drip_bat", "drip_bat"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)),
                     {EventKind::Died, EventKind::StatusChanged}) ==
          Texts{"Died @0", "StatusChanged @1 might 2"});
    CHECK(fight.view().enemies[1].intention ==
          Intention{.kind = MoveKind::Attack,
                    .amount = 5,
                    .parts = {basePart(3), statusPart(Status::Might, 2)},
                    .move = "swoop"});
    CHECK(amountsOf(endOfTurn(fight), EventKind::Damaged) ==
          std::vector<int>{5});

    // The last one has no one to frenzy
    REQUIRE(fight.apply(Choice::play(0, 1)));
    CHECK(eventTexts(choose(fight, Choice::play(0, 1)),
                     {EventKind::Died, EventKind::StatusChanged,
                      EventKind::FightWon}) ==
          Texts{"Died @1", "FightWon"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("With three bats, each death frenzies every bat still alive")
{
    const Catalog catalog = starterCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 15),
                                   {"drip_bat", "drip_bat", "drip_bat"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(statusChanges(choose(fight, Choice::play(0, 0))) ==
          std::vector<StatusChange>{{1, Status::Might, 2},
                                    {2, Status::Might, 2}});
    REQUIRE(fight.apply(Choice::play(0, 1)));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(statusChanges(choose(fight, Choice::play(0, 1))) ==
          std::vector<StatusChange>{{2, Status::Might, 2}});
    CHECK(fight.state().enemies[2].statuses.might == 4);
    CHECK(fight.seenIntention(2) ==
          Intention{.kind = MoveKind::Attack,
                    .amount = 7,
                    .parts = {basePart(3), statusPart(Status::Might, 4)},
                    .move = "swoop"});
}

TEST_CASE("A frenzy comes between two hits of one card, and after a Bleed")
{
    // Sweep kills both bats, which a Pick Swing and a Poke have each brought
    // to 4: the left dies, the right gains its Might, and then dies
    const Catalog catalog = chapter11Catalog();
    Fight fight(catalog,
                setupWith({"pick_swing", "poke", "pick_swing", "poke",
                           "sweep"},
                          {"drip_bat", "drip_bat"}));
    for (const int bat : {0, 0, 1, 1})
    {
        REQUIRE(fight.apply(Choice::play(0, bat)));
    }
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played sweep#4", "StaminaChanged -1", "Damaged @0 4",
                "Died @0", "StatusChanged @1 might 2", "Damaged @1 4",
                "Died @1", "Discarded sweep#4", "FightWon"});

    // A bat its Bleed kills as the enemies' turn ends has already swooped,
    // so the other's frenzy counts from the next enemies' turn
    Fight bled(catalog, setupWith({"pick_swing", "poke", "open_wound",
                                   "brace", "brace"},
                                  {"drip_bat", "drip_bat"}));
    REQUIRE(bled.apply(Choice::play(0, 0)));
    REQUIRE(bled.apply(Choice::play(0, 0)));
    REQUIRE(bled.apply(Choice::play(0, 0)));
    CHECK(eventTexts(endOfTurn(bled),
                     {EventKind::Damaged, EventKind::Died,
                      EventKind::StatusChanged}) ==
          Texts{"Damaged 3", "Damaged 3", "Damaged @0 4", "Died @0",
                "StatusChanged @1 might 2"});
    CHECK(amountsOf(endOfTurn(bled), EventKind::Damaged) ==
          std::vector<int>{5});
}

TEST_CASE("An enemy's EnemyDied trigger is for another's death, not its own")
{
    // Each Mourner lowers the Light when another enemy dies. The first's
    // death makes only the second act, and the second's makes no one act
    const Catalog catalog = chapter11Catalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 5),
                                   {"mourner", "mourner"}));
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)),
                     {EventKind::Died, EventKind::LightChanged}) ==
          Texts{"Died @0", "LightChanged -1"});
    CHECK(eventTexts(choose(fight, Choice::play(0, 1)),
                     {EventKind::Died, EventKind::LightChanged,
                      EventKind::FightWon}) ==
          Texts{"Died @1", "FightWon"});
}

TEST_CASE("A fight with finds and Gear replays to the same end and hash")
{
    // The first fight, with Belay Rig and Lamp Oil in its deck, and three
    // finds. A record doesn't hold the finds, so its setup must have them
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = firstFight();
    setup.deck.push_back("belay_rig");
    setup.deck.push_back("lamp_oil");
    setup.finds = {"old_helmet", "glowstone", "water_flask"};
    Fight fight(catalog, setup);
    playSimply(fight);
    REQUIRE(fight.state().over);
    checkEventsAddUp(fight, setup);

    Fight again(catalog, setup);
    CHECK(replay(again, recordOf(fight)));
    CHECK(again.state().describe() == fight.state().describe());
    CHECK(again.hash() == fight.hash());

    // The finds are part of the fight, and of its hash
    FightSetup bare = setup;
    bare.finds.clear();
    CHECK(Fight(catalog, bare).hash() != Fight(catalog, setup).hash());
}
