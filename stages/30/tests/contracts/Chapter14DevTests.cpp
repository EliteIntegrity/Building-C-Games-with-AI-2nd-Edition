// Chapter 14's tests of the dev screen's commands in play: giving the hero a
// card, and setting someone's health, as choices, each with its one event.
// Their records and replays are in Chapter14RecordTests.cpp
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, choices and events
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

TEST_CASE("The dev commands are choices, made with giveCard() and setHealth()")
{
    const Choice give = Choice::giveCard("heavy_hammer");
    CHECK(give.kind == ChoiceKind::GiveCard);
    CHECK(give.id == "heavy_hammer");
    CHECK(give.card == 0);
    CHECK(give.target == NO_TARGET);
    CHECK(give.amount == 0);

    const Choice health = Choice::setHealth(20, NO_TARGET);
    CHECK(health.kind == ChoiceKind::SetHealth);
    CHECK(health.amount == 20);
    CHECK(health.target == NO_TARGET);
    CHECK(health.card == 0);
    CHECK(health.id.empty());
    CHECK(Choice::setHealth(5, 1).target == 1);

    // Each is told apart from every other, and the earlier choices have no
    // id and no amount
    CHECK(Choice::giveCard("brace") != Choice::giveCard("heavy_hammer"));
    CHECK(Choice::setHealth(5, 0) != Choice::setHealth(5, 1));
    CHECK(Choice::setHealth(5, 0) != Choice::setHealth(6, 0));
    CHECK(Choice::setHealth(0, NO_TARGET) != Choice::endTurn());
    CHECK(Choice::giveCard("") != Choice::endTurn());
    CHECK(Choice::endTurn().id.empty());
    CHECK(Choice::endTurn().amount == 0);
    CHECK(Choice::play(3, 0).id.empty());
    CHECK(Choice::play(3, 0).amount == 0);

    // HealthSet is the newest kind of event, at the end, so the others keep
    // their numbers
    CHECK(static_cast<int>(EventKind::HealthSet) ==
          static_cast<int>(EventKind::Arrived) + 1);
}

TEST_CASE("Giving a card puts a new one at the end of the hand, and no more")
{
    // The mixed deck's 12 cards are numbered 0 to 11, so the first card
    // given is 12, and the next 13. Nothing is paid, and a card given is
    // played like any other
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup = setupWith(mixedDeck(), {"pale_crawler"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::giveCard("heavy_hammer"))) ==
          Texts{"CardAdded heavy_hammer#12 hand"});
    CHECK(fight.state().hand.size() == 6);
    CHECK(fight.state().hand.back() == Card{"heavy_hammer", 12});
    CHECK(fight.view().hand == fight.state().hand);
    CHECK(fight.state().stamina == 3);
    CHECK(fight.choices() ==
          std::vector<Choice>{Choice::giveCard("heavy_hammer")});
    CHECK(eventTexts(choose(fight, Choice::giveCard("brace"))) ==
          Texts{"CardAdded brace#13 hand"});
    CHECK(explainedTexts(choose(fight, Choice::play(5, 0))) ==
          Texts{"Damaged @0 14 by hero heavy_hammer: base 14"});
    CHECK(fight.state().discardPile ==
          std::vector<Card>{{"heavy_hammer", 12}});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A card given is numbered as an added card is, after those before")
{
    // One given, and then the two Rocks that Gather Rocks adds, and then
    // another given, each the next number after the deck's 3
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup =
        setupWith({"gather_rocks", "brace", "brace"}, {"dummy"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::giveCard("tap"))) ==
          Texts{"CardAdded tap#3 hand"});
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET)),
                     {EventKind::CardAdded}) ==
          Texts{"CardAdded rock#4 hand", "CardAdded rock#5 hand"});
    CHECK(eventTexts(choose(fight, Choice::giveCard("tap"))) ==
          Texts{"CardAdded tap#6 hand"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Giving a card isn't playing one, so no moment comes")
{
    // Tally, in play, gives Guard whenever a card is played, and the Echo
    // Shell Light. Neither acts as a card is given, Gear among them
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup =
        setupWithFinds({"tally", "brace"}, {"dummy"}, {"echo_shell"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(choose(fight, Choice::giveCard("brace"))) ==
          Texts{"CardAdded brace#2 hand"});
    CHECK(eventTexts(choose(fight, Choice::giveCard("belay_rig"))) ==
          Texts{"CardAdded belay_rig#3 hand"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Setting the hero's health sets it, with HealthSet, and no more")
{
    // Down or up, to the most, to what it is already, or to 1. No Guard is
    // lost, no Stamina is paid, and no find acts or breaks: not the Scar
    // Charm, which acts when the hero is hurt, nor the Lucky Carabiner
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup =
        setupWithFinds(copies("brace", 10), {"pale_crawler"},
                       {"lucky_carabiner", "scar_charm"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(choose(fight, Choice::setHealth(20, NO_TARGET))) ==
          Texts{"HealthSet 20"});
    CHECK(fight.state().health == 20);
    CHECK(fight.state().maxHealth == 50);
    CHECK(fight.view().health == 20);
    CHECK(fight.state().guard == 4);
    CHECK(fight.state().stamina == 2);
    for (const int health : {50, 50, 1})
    {
        CAPTURE(health);
        CHECK(eventTexts(choose(fight, Choice::setHealth(health, NO_TARGET))) ==
              Texts{"HealthSet " + std::to_string(health)});
        CHECK(fight.state().health == health);
    }
    CHECK(fight.state().finds == std::vector<Find>{{"lucky_carabiner", false},
                                                   {"scar_charm", false}});

    // The fight goes on from it: the Bite gets 2 past the Guard, which would
    // take the last of the hero's 1, so the Lucky Carabiner keeps it
    CHECK(eventTexts(endOfTurn(fight),
                     {EventKind::Damaged, EventKind::FindBroke}) ==
          Texts{"Damaged 0 blocked 4", "FindBroke 0"});
    CHECK(fight.state().health == 1);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Setting an enemy's health sets the one at the choice's target")
{
    // It isn't a hit, so no one is hurt and no one frenzies. A Pick Swing
    // then kills the one set to 1, and the other frenzies, as it would
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup = setupWith(mixedDeck(), {"drip_bat", "drip_bat"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::setHealth(1, 1))) ==
          Texts{"HealthSet @1 1"});
    CHECK(fight.state().enemies[1].health == 1);
    CHECK(fight.state().enemies[1].maxHealth == 10);
    CHECK(fight.state().enemies[0].health == 10);
    CHECK(fight.view().enemies[1].health == 1);
    CHECK(eventTexts(choose(fight, Choice::play(0, 1)),
                     {EventKind::Damaged, EventKind::Died,
                      EventKind::StatusChanged}) ==
          Texts{"Damaged @1 1", "Died @1", "StatusChanged @0 might 2"});

    // and up, to the most
    CHECK(eventTexts(choose(fight, Choice::setHealth(10, 0))) ==
          Texts{"HealthSet @0 10"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A health out of range, or no one's, or a card not there is refused")
{
    // The hero's most is 50, the husk's 3 and the Crawler's 24. No one's
    // health is set to 0, and nor is a dead enemy's, or that of a place
    // with no enemy
    const Catalog catalog = chapter14Catalog();
    Fight fight(catalog, setupWith(mixedDeck(), {"husk", "pale_crawler"}));
    for (const int health : {0, -1, 51})
    {
        CAPTURE(health);
        CHECK(refuses(fight, Choice::setHealth(health, NO_TARGET)));
    }
    CHECK(refuses(fight, Choice::setHealth(4, 0)));
    CHECK(refuses(fight, Choice::setHealth(25, 1)));
    CHECK(refuses(fight, Choice::setHealth(0, 1)));
    CHECK(refuses(fight, Choice::setHealth(5, 2)));
    CHECK(refuses(fight, Choice::setHealth(5, -2)));
    CHECK(fight.canApply(Choice::setHealth(50, NO_TARGET)));
    CHECK(fight.canApply(Choice::setHealth(3, 0)));
    CHECK(fight.canApply(Choice::setHealth(24, 1)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.state().enemies[0].health == 0);
    CHECK(refuses(fight, Choice::setHealth(2, 0)));

    // A card the catalog doesn't have isn't given
    CHECK(refuses(fight, Choice::giveCard("no_such_card")));
    CHECK(refuses(fight, Choice::giveCard("Brace")));
    CHECK(refuses(fight, Choice::giveCard("")));

    // and once the fight is over, no command is allowed
    Fight over(catalog, setupWith({"pick_swing", "brace"}, {"husk"}));
    REQUIRE(over.apply(Choice::play(0, 0)));
    REQUIRE(over.state().over);
    CHECK(refuses(over, Choice::giveCard("brace")));
    CHECK(refuses(over, Choice::setHealth(10, NO_TARGET)));
}

TEST_CASE("An enemy whose health is set plans by it as the next turn starts")
{
    // From seed 0, the Tunnel Worm crushes, and then burrows, as its
    // pattern says. Set below half its 30 in the first turn, it keeps the
    // Crush it planned, and its rule makes it crush again in the second, in
    // place of the Burrow. At 15, half its most, it burrows
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup = setupWith(copies("brace", 20), {"tunnel_worm"});
    Fight plain(catalog, setup);
    REQUIRE(plansOf(plain) == Plans{"crush"});
    endTurns(plain, 1);
    CHECK(plansOf(plain) == Plans{"burrow"});

    Fight half(catalog, setup);
    REQUIRE(half.apply(Choice::setHealth(15, 0)));
    endTurns(half, 1);
    CHECK(plansOf(half) == Plans{"burrow"});

    Fight below(catalog, setup);
    REQUIRE(below.apply(Choice::setHealth(14, 0)));
    CHECK(plansOf(below) == Plans{"crush"});
    CHECK(below.state().enemies[0].rulesUsed.empty());
    CHECK(below.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 12, .move = "crush"});
    endTurns(below, 1);
    CHECK(plansOf(below) == Plans{"crush"});
    CHECK(below.state().enemies[0].rulesUsed == std::vector<int>{0});
    checkEventsAddUp(below, setup);
}
