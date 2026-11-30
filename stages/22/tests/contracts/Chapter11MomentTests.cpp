// Chapter 11's tests of the moments and the triggers that act at them: when
// each moment comes, whose triggers act and in what order, moments inside
// moments, and a fight won or lost in the middle of a step. The real finds
// are in Chapter11FindTests.cpp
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

// Ends the turn, and gives back the events from the next turn's start
static std::vector<Event> nextTurn(Fight& fight)
{
    return splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
        .second;
}

// "Drew brace#first" and so on, for this many Braces
static Texts drewBraces(int first, int count)
{
    Texts drew;
    for (int number = first; number < first + count; ++number)
    {
        drew.push_back("Drew brace#" + std::to_string(number));
    }
    return drew;
}

// These texts, and then those
static Texts joined(Texts first, const Texts& then)
{
    first.insert(first.end(), then.begin(), then.end());
    return first;
}

TEST_CASE("FightStart comes before the first turn: the finds', then enemies'")
{
    // The Old Helmet gives 6 Guard and the Climbing Gloves 1 Might, then the
    // Rager gains 3 Might and the Warden 2 Footing
    const Catalog catalog = chapter11Catalog();
    FightSetup setup =
        setupWithFinds(copies("brace", 10), {"rager", "warden"},
                       {"old_helmet", "climbing_gloves"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(fight.events()) ==
          joined({"FightStarted", "FindWoke 0", "GuardGained 6", "FindWoke 1",
                  "StatusChanged might 1", "StatusChanged @0 might 3",
                  "StatusChanged @1 footing 2", "TurnStarted 1",
                  "StaminaChanged 3"},
                 drewBraces(0, 5)));
    checkEventsAddUp(fight, setup);

    // A shuffle comes before it
    setup.shuffleDeck = true;
    setup.seed = FIRST_FIGHT_SEED;
    Fight shuffled(catalog, setup);
    REQUIRE(shuffled.events().size() >= 3);
    CHECK(eventText(shuffled.events()[1]) == "Shuffled 10");
    CHECK(eventText(shuffled.events()[2]) == "FindWoke 0");
}

TEST_CASE("Guard from FightStart lasts until the second turn starts")
{
    // The Old Helmet's 6 and a Brace's 4 take all of the Bite, and the 4
    // left are lost as the second turn starts
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWithFinds(
        copies("brace", 10), {"pale_crawler"}, {"old_helmet"});
    Fight fight(catalog, setup);
    CHECK(fight.state().guard == 6);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const std::vector<Event> ending = choose(fight, Choice::endTurn());
    CHECK(eventTexts(ending, {EventKind::Damaged, EventKind::GuardLost}) ==
          Texts{"Damaged 0 blocked 6", "GuardLost 4"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("TurnStart comes as each turn starts, the first too, once it's drawn")
{
    // The Tin of Tea gives 1 Stamina, on top of the turn's 3, and the
    // Turtle gains 3 Guard, which it loses as the enemies' turn starts
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup =
        setupWithFinds(copies("brace", 10), {"turtle"}, {"tin_of_tea"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(fight.events()) ==
          joined(joined({"FightStarted", "TurnStarted 1", "StaminaChanged 3"},
                        drewBraces(0, 5)),
                 {"FindWoke 0", "StaminaChanged 1", "GuardGained @0 3"}));
    CHECK(fight.state().stamina == 4);
    CHECK(eventTexts(choose(fight, Choice::endTurn())) ==
          joined(joined({"TurnEnded", "Discarded brace#0", "Discarded brace#1",
                         "Discarded brace#2", "Discarded brace#3",
                         "Discarded brace#4", "StaminaChanged -4",
                         "GuardLost @0 3", "TurnStarted 2", "LightChanged -1",
                         "StaminaChanged 3"},
                        drewBraces(5, 5)),
                 {"FindWoke 0", "StaminaChanged 1", "GuardGained @0 3"}));
    checkEventsAddUp(fight, setup);
}

TEST_CASE("TurnEnd comes once the hero's statuses tick: finds, Gear, enemies")
{
    // Open Vein's Bleed ticks first. Then the Watch Fire gives 3 Guard, the
    // Ember Trap hits every enemy for 2, and the Lurker takes 1 Light. Then
    // the Crawler bites into the Watch Fire's Guard
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWithFinds(
        {"ember_trap", "open_vein", "brace", "brace", "brace"},
        {"dummy", "pale_crawler", "lurker"}, {"watch_fire"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(endOfTurn(fight)) ==
          Texts{"TurnEnded", "Discarded brace#2", "Discarded brace#3",
                "Discarded brace#4", "StaminaChanged -3", "Damaged 3",
                "StatusChanged bleed -2", "FindWoke 0", "GuardGained 3",
                "Damaged @0 2", "Damaged @1 2", "Damaged @2 2",
                "LightChanged -1", "EnemyMoved @1 0", "Damaged 3 blocked 3"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A status given at TurnEnd lasts until the hero's next turn ends")
{
    // The Hexer exposes the hero as each turn ends, after the hero's
    // statuses have ticked, so the Crawler to its right bites for 8
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup =
        setupWith(copies("brace", 15), {"hexer", "pale_crawler"});
    Fight fight(catalog, setup);
    const std::vector<EventKind> exposed = {EventKind::StatusChanged,
                                            EventKind::Damaged};
    CHECK(eventTexts(endOfTurn(fight), exposed) ==
          Texts{"StatusChanged exposed 1", "Damaged 8"});
    CHECK(eventTexts(endOfTurn(fight), exposed) ==
          Texts{"StatusChanged exposed -1", "StatusChanged exposed 1",
                "Damaged 8"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("CardPlayed comes once a card's effects are done: finds, enemies")
{
    // The Echo Shell gives 1 Light, and then the Stoker gains 1 Might, after
    // the card's effects and before it goes where a played card goes. At
    // MAX_LIGHT the Echo Shell still wakes, though its Light changes nothing
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWithFinds(
        {"pick_swing", "lamp_oil", "brace", "brace", "brace"}, {"stoker"},
        {"echo_shell"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, 0))) ==
          Texts{"Played @0 pick_swing#0", "StaminaChanged -1", "Damaged @0 5",
                "FindWoke 0", "LightChanged 1", "StatusChanged @0 might 1",
                "Discarded pick_swing#0"});
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played lamp_oil#1", "StaminaChanged -1", "LightChanged 3",
                "FindWoke 0", "StatusChanged @0 might 1",
                "UsedUp lamp_oil#1"});
    CHECK(fight.state().light == MAX_LIGHT);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A card that beats the hero has no CardPlayed, but goes its way")
{
    // Tally isn't in play yet as it's played, but the Echo Shell sees it.
    // Blood Oath's 10 beats the hero, so neither sees it, and it's still
    // used up
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWithFinds({"tally", "blood_oath", "brace"},
                                      {"dummy"}, {"echo_shell"});
    setup.health = 10;
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played tally#0", "FindWoke 0", "LightChanged 1",
                "PutInPlay tally#0"});
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played blood_oath#1", "Damaged 10", "UsedUp blood_oath#1",
                "FightLost"});
    CHECK(fight.state().usedUpPile == std::vector<Card>{{"blood_oath", 1}});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("LightChanged comes just after each change of the Light, and only")
{
    // The Flicker Charm gives 1 Guard as Trim the Wick raises the Light,
    // and as the lamp burns down, after the Guard the turn's start took
    const Catalog catalog = chapter11Catalog();
    const std::vector<std::string> deck = {"trim_the_wick", "brace", "brace",
                                           "brace", "brace", "trim_the_wick"};
    const FightSetup setup =
        setupWithFinds(deck, {"dummy"}, {"flicker_charm"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played trim_the_wick#0", "LightChanged 1", "FindWoke 0",
                "GuardGained 1", "Drew trim_the_wick#5",
                "Discarded trim_the_wick#0"});
    CHECK(eventTexts(nextTurn(fight),
                     {EventKind::GuardLost, EventKind::LightChanged,
                      EventKind::FindWoke, EventKind::GuardGained}) ==
          Texts{"GuardLost 1", "LightChanged -1", "FindWoke 0",
                "GuardGained 1"});
    checkEventsAddUp(fight, setup);

    // At MAX_LIGHT, Trim the Wick changes nothing, so nothing comes
    FightSetup full = setup;
    full.light = MAX_LIGHT;
    Fight bright(catalog, full);
    CHECK(eventTexts(choose(bright, Choice::play(0, NO_TARGET))) ==
          Texts{"Played trim_the_wick#0", "Drew trim_the_wick#5",
                "Discarded trim_the_wick#0"});
}

TEST_CASE("Hurt comes when its holder loses health and lives")
{
    // The Glowworm raises the Light by 1 when it's hurt, but not when its
    // Guard takes the hit, and not when the hit kills it
    const Catalog catalog = chapter11Catalog();
    const std::vector<EventKind> seen = {EventKind::Damaged, EventKind::Died,
                                         EventKind::LightChanged};
    Fight fight(catalog, setupWith({"pick_swing", "shield_enemy",
                                    "pick_swing", "brace", "brace"},
                                   {"glowworm"}));
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)), seen) ==
          Texts{"Damaged @0 5", "LightChanged 1"});
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)), seen) ==
          Texts{"Damaged @0 0 blocked 5"});
    Fight killed(catalog, setupWith({"heavy_hit", "pick_swing", "brace"},
                                    {"glowworm"}));
    CHECK(eventTexts(choose(killed, Choice::play(0, 0)), seen) ==
          Texts{"Damaged @0 9", "LightChanged 1"});
    CHECK(eventTexts(choose(killed, Choice::play(0, 0)), seen) ==
          Texts{"Damaged @0 3", "Died @0"});

    // An enemy's Bleed hurts it too
    Fight bleeding(catalog, setupWith({"open_wound", "brace"}, {"glowworm"}));
    REQUIRE(bleeding.apply(Choice::play(0, 0)));
    CHECK(eventTexts(endOfTurn(bleeding),
                     {EventKind::Damaged, EventKind::LightChanged,
                      EventKind::StatusChanged}) ==
          Texts{"Damaged 1", "Damaged @0 4", "LightChanged 1",
                "StatusChanged @0 bleed -2"});
}

TEST_CASE("Only the hurt one's triggers act: the hero's finds for the hero")
{
    // The Scar Charm gives the hero 2 Guard when the hero is hurt: not when
    // the Glowworm is, and not when the Guard takes all of a hit
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWithFinds(
        copies("pick_swing", 10), {"pale_crawler", "glowworm"},
        {"scar_charm"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, 1)),
                     {EventKind::Damaged, EventKind::FindWoke}) ==
          Texts{"Damaged @1 5"});
    CHECK(eventTexts(endOfTurn(fight),
                     {EventKind::Damaged, EventKind::FindWoke,
                      EventKind::GuardGained}) ==
          Texts{"Damaged 6", "FindWoke 0", "GuardGained 2",
                "Damaged 0 blocked 1"});
    checkEventsAddUp(fight, setup);

    // A Bleed hurts, and the Scar Charm acts before the Bleed halves
    Fight bleeding(catalog, setupWithFinds({"open_vein", "brace"}, {"dummy"},
                                           {"scar_charm"}));
    REQUIRE(bleeding.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(endOfTurn(bleeding),
                     {EventKind::Damaged, EventKind::FindWoke,
                      EventKind::GuardGained, EventKind::StatusChanged}) ==
          Texts{"Damaged 3", "FindWoke 0", "GuardGained 2",
                "StatusChanged bleed -2"});
}

TEST_CASE("EnemyDied comes just after Died: the finds, then the other enemies")
{
    // The Trophy Tooth heals the hero 2, and then the other Drip Bat's
    // frenzy gives it 2 Might, before the Pick Swing is discarded
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWithFinds(copies("pick_swing", 10),
                                      {"drip_bat", "drip_bat"},
                                      {"trophy_tooth"});
    setup.health = 40;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(eventTexts(choose(fight, Choice::play(0, 0))) ==
          Texts{"Played @0 pick_swing#1", "StaminaChanged -1", "Damaged @0 5",
                "Died @0", "FindWoke 0", "Healed 2",
                "StatusChanged @1 might 2", "Discarded pick_swing#1"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("At one moment: the finds, the Gear as it went in play, enemies")
{
    // As the second turn starts, the Tin of Tea, then the Gear, and then
    // the Turtle. Pitons gives 2 and Belay Rig 3, in whichever order they
    // were played
    const Catalog catalog = chapter11Catalog();
    const std::vector<std::vector<std::string>> orders = {
        {"pitons", "belay_rig"}, {"belay_rig", "pitons"}};
    for (const std::vector<std::string>& order : orders)
    {
        CAPTURE(order[0]);
        std::vector<std::string> deck = order;
        for (const std::string& id : copies("brace", 8))
        {
            deck.push_back(id);
        }
        const FightSetup setup =
            setupWithFinds(deck, {"turtle"}, {"tin_of_tea"});
        Fight fight(catalog, setup);
        REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
        REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
        const std::string first = order[0] == "pitons" ? "2" : "3";
        const std::string second = order[0] == "pitons" ? "3" : "2";
        CHECK(eventTexts(nextTurn(fight),
                         {EventKind::FindWoke, EventKind::StaminaChanged,
                          EventKind::GuardGained}) ==
              Texts{"StaminaChanged 3", "FindWoke 0", "StaminaChanged 1",
                    "GuardGained " + first, "GuardGained " + second,
                    "GuardGained @0 3"});
        checkEventsAddUp(fight, setup);
    }
}

TEST_CASE("A moment that comes inside another is dealt with at once")
{
    // At Light 3, Trim the Wick raises the Light to 4, and at that change
    // the Down Charm lowers it to 3 again. That's a fall, so the Glowstone
    // gives its 5 Guard inside the Down Charm's change, before Trim the
    // Wick goes on to draw its card
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWithFinds(
        {"trim_the_wick", "brace", "brace", "brace", "brace", "brace"},
        {"dummy"}, {"down_charm", "glowstone"});
    setup.light = 3;
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played trim_the_wick#0", "LightChanged 1", "FindWoke 0",
                "LightChanged -1", "FindWoke 1", "GuardGained 5",
                "Drew brace#5", "Discarded trim_the_wick#0"});
    CHECK(fight.state().light == 3);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A trigger never acts while it's acting, so every choice ends")
{
    // The Up Charm raises the Light whenever it changes, and the Down Charm
    // lowers it. Each acts at the Trim's change, and each acts inside the
    // other, but never inside itself
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup =
        setupWithFinds({"trim_the_wick", "brace", "brace", "brace", "brace",
                        "brace"},
                       {"dummy"}, {"up_charm", "down_charm"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played trim_the_wick#0", "LightChanged 1", "FindWoke 0",
                "LightChanged 1", "FindWoke 1", "LightChanged -1",
                "FindWoke 1", "LightChanged -1", "FindWoke 0",
                "LightChanged 1", "Drew brace#5",
                "Discarded trim_the_wick#0"});
    CHECK(fight.state().light == 7);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A trigger acts only if its holder can when its turn comes")
{
    // The Ember Trap kills the Wisp before the Wisp's own TurnEnd trigger
    // comes, so the Light doesn't drop then. Without the trap, it does
    const Catalog catalog = chapter11Catalog();
    Fight fight(catalog, setupWith({"ember_trap", "brace", "brace", "brace",
                                    "brace"},
                                   {"wisp", "dummy"}));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(endOfTurn(fight)) ==
          Texts{"TurnEnded", "Discarded brace#1", "Discarded brace#2",
                "Discarded brace#3", "Discarded brace#4", "StaminaChanged -3",
                "Damaged @0 2", "Died @0", "Damaged @1 2"});
    Fight wisp(catalog, setupWith({}, {"wisp", "dummy"}));
    CHECK(eventTexts(endOfTurn(wisp), {EventKind::LightChanged}) ==
          Texts{"LightChanged -1"});
}

TEST_CASE("The fight is won once the step the last enemy died in is done")
{
    // Finishing Blow kills the husk and then heals 3, Tally's CardPlayed
    // comes, the card is discarded, and then FightEnd's Water Flask heals 4
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWithFinds({"tally", "finishing_blow", "brace"},
                                      {"husk"}, {"water_flask"});
    setup.health = 40;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(choose(fight, Choice::play(0, 0))) ==
          Texts{"Played @0 finishing_blow#1", "Damaged @0 3", "Died @0",
                "Healed 3", "GuardGained 1", "Discarded finishing_blow#1",
                "FindWoke 0", "Healed 4", "FightWon"});
    CHECK(fight.state().health == 47);
    checkEventsAddUp(fight, setup);

    // At TurnEnd, the enemies' turn never comes
    Fight trapped(catalog, setupWith({"ember_trap", "brace", "brace",
                                      "brace", "brace"},
                                     {"wisp"}));
    REQUIRE(trapped.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(choose(trapped, Choice::endTurn())) ==
          Texts{"TurnEnded", "Discarded brace#1", "Discarded brace#2",
                "Discarded brace#3", "Discarded brace#4", "StaminaChanged -3",
                "Damaged @0 2", "Died @0", "FightWon"});
    CHECK(trapped.state().turn == 1);

    // As the enemies' turn ends, with a Bleed, the next turn never starts
    Fight bled(catalog, setupWith({"open_wound", "brace", "brace", "brace",
                                   "brace"},
                                  {"husk"}));
    REQUIRE(bled.apply(Choice::play(0, 0)));
    CHECK(eventTexts(choose(bled, Choice::endTurn())) ==
          Texts{"TurnEnded", "Discarded brace#1", "Discarded brace#2",
                "Discarded brace#3", "Discarded brace#4", "StaminaChanged -3",
                "Damaged @0 3", "Died @0", "FightWon"});

    // At FightStart, the first turn never starts
    Fight blasted(catalog, setupWithFinds({"brace"}, {"husk", "husk"},
                                          {"blasting_cap"}));
    CHECK(eventTexts(blasted.events()) ==
          Texts{"FightStarted", "FindWoke 0", "Damaged @0 3", "Died @0",
                "Damaged @1 3", "Died @1", "FightWon"});
    CHECK(blasted.state().turn == 0);
    CHECK(blasted.state().won);
    CHECK(refuses(blasted, Choice::endTurn()));
}

TEST_CASE("When the hero is beaten, nothing more happens at all")
{
    // A Bleed that beats the hero as the turn ends: it doesn't halve, the
    // Watch Fire's TurnEnd never comes, and nor does the enemies' turn
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWithFinds({"open_vein", "brace"},
                                      {"pale_crawler"}, {"watch_fire"});
    setup.health = 3;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(choose(fight, Choice::endTurn())) ==
          Texts{"TurnEnded", "Discarded brace#1", "StaminaChanged -3",
                "Damaged 3", "FightLost"});
    checkEventsAddUp(fight, setup);

    // A FightEnd trigger that beats the hero loses the fight it would have
    // won: the Cursed Coin's 5 to the hero's last 3
    FightSetup cursed = setupWithFinds({"pick_swing", "brace"}, {"husk"},
                                       {"cursed_coin"});
    cursed.health = 3;
    Fight coin(catalog, cursed);
    CHECK(eventTexts(choose(coin, Choice::play(0, 0))) ==
          Texts{"Played @0 pick_swing#0", "StaminaChanged -1", "Damaged @0 3",
                "Died @0", "Discarded pick_swing#0", "FindWoke 0", "Damaged 3",
                "FightLost"});
    CHECK(coin.state().over);
    CHECK_FALSE(coin.state().won);
    checkEventsAddUp(coin, cursed);
}

TEST_CASE("PlaceEntered never comes in a fight")
{
    // The Waystone heals as the hero arrives at a place, which no fight is
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWithFinds(copies("pick_swing", 10),
                                      {"husk", "dummy"}, {"waystone"});
    setup.health = 40;
    Fight fight(catalog, setup);
    playSimply(fight);
    CHECK(fight.state().won);
    CHECK(eventsOf(fight.events(), EventKind::FindWoke).empty());
    CHECK(eventsOf(fight.events(), EventKind::Healed).empty());
    checkEventsAddUp(fight, setup);
}
