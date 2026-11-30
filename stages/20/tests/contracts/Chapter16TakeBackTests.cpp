// Chapter 16's tests of taking a card back: which choices can be taken back,
// and why the others can't, in words the screen can show; how a take-back
// puts the fight exactly as it was; and the record, which holds only the
// choices that stand, so it replays to the fight as it ended
#include <optional>  // std::optional, for a record read from its text
#include <string>    // std::string, for ids, reasons and fights described
#include <vector>    // std::vector, for decks, events and choices
#include "doctest/doctest.h"
#include "Chapter14Helpers.h"
#include "Chapter16TakeBackHelpers.h"

using namespace rules;
using namespace takeback;
using Plans = std::vector<std::string>;
using Texts = std::vector<std::string>;

TEST_CASE("A card played can be taken back, putting the fight as it was")
{
    // The mixed deck's first hand is Pick Swing, Brace, Pick Swing, Brace
    // and Pick Swing, numbered 0 to 4, against a Pale Crawler with 24
    // health. Before anything is played, there's nothing to take back
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup = setupWith(mixedDeck(), {"pale_crawler"});
    Fight fight(catalog, setup);
    CHECK(TakeBackRefusal{}.reason == TakeBackReason::None);
    checkNothingThisTurn(fight);
    const Kept start = keep(fight);

    // The Pick Swing at place 2 takes 5 of the Crawler's health and a
    // Stamina, and taking it back gives both back, and the card its place
    REQUIRE(fight.apply(Choice::play(2, 0)));
    CHECK(fight.state().enemies[0].health == 19);
    CHECK(fight.state().stamina == 2);
    CHECK(fight.state().discardPile == std::vector<Card>{{"pick_swing", 2}});
    takeBackLast(fight);
    checkAsKept(fight, start);
    CHECK(fight.state().enemies[0].health == 24);
    CHECK(fight.state().stamina == 3);
    CHECK(fight.state().hand[2] == Card{"pick_swing", 2});
    CHECK(fight.state().hand.size() == 5);
    CHECK(fight.state().discardPile.empty());
    CHECK(fight.choices().empty());
    checkNothingThisTurn(fight);

    // A Brace's 4 Guard goes back the same way
    REQUIRE(fight.apply(Choice::play(1, NO_TARGET)));
    CHECK(fight.state().guard == 4);
    takeBackLast(fight);
    checkAsKept(fight, start);
    CHECK(fight.state().guard == 0);

    // The fight goes on as if neither had been played: the same Pick Swing
    // makes the very events it would have, and so does the turn's end
    Fight plain(catalog, setup);
    CHECK(sameEvents(choose(fight, Choice::play(2, 0)),
                     choose(plain, Choice::play(2, 0))));
    CHECK(sameEvents(choose(fight, Choice::endTurn()),
                     choose(plain, Choice::endTurn())));
    CHECK(fight.hash() == plain.hash());
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Several cards are taken back in a row, the last first")
{
    // Belay Rig is Gear, costing 2; a Rock is used up once it's played;
    // Chalk the Wall is kept; and Gather Rocks adds two Rocks to the hand,
    // numbered 6 and 7, after the deck's 6 cards. Each is taken back in
    // turn, from the last, and the fight is as it was before each
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup = setupWith({"belay_rig", "rock", "chalk_the_wall",
                                        "gather_rocks", "brace", "brace"},
                                       {"dummy"});
    Fight fight(catalog, setup);
    std::vector<Kept> kept{keep(fight)};
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.state().inPlay == std::vector<Card>{{"belay_rig", 0}});
    CHECK(fight.state().stamina == 1);
    kept.push_back(keep(fight));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 18);
    CHECK(fight.state().usedUpPile == std::vector<Card>{{"rock", 1}});
    kept.push_back(keep(fight));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.state().guard == 2);
    CHECK(fight.state().discardPile ==
          std::vector<Card>{{"chalk_the_wall", 2}});
    kept.push_back(keep(fight));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.state().hand ==
          std::vector<Card>{{"brace", 4}, {"rock", 6}, {"rock", 7}});

    while (!kept.empty())
    {
        CAPTURE(kept.size());
        takeBackLast(fight);
        checkAsKept(fight, kept.back());
        kept.pop_back();
    }
    CHECK(fight.state().inPlay.empty());
    CHECK(fight.state().usedUpPile.empty());
    CHECK(fight.state().stamina == 3);
    CHECK(fight.state().enemies[0].health == 20);
    checkNothingThisTurn(fight);

    // The Rocks added again have the numbers they had, as if they'd never
    // been added
    CHECK(eventTexts(choose(fight, Choice::play(3, NO_TARGET)),
                     {EventKind::CardAdded}) ==
          Texts{"CardAdded rock#6 hand", "CardAdded rock#7 hand"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Statuses, and what Gear's triggers gave, are put back")
{
    // Tally is Gear: whenever a card is played, it gives 1 Guard. War Cry
    // gives the hero 2 Might, Expose gives the Crawler 2 Exposed, and then
    // Chisel Strike deals it 3, plus 2 for the Might and 2 for the Exposed,
    // and 3 Bleed. Taking each back takes back Tally's Guard for it too
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup = setupWith(
        {"tally", "war_cry", "expose", "chisel_strike", "brace"},
        {"pale_crawler"});
    Fight fight(catalog, setup);
    const Kept start = keep(fight);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const Kept geared = keep(fight);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const Kept cried = keep(fight);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const Kept exposed = keep(fight);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 17);
    CHECK(fight.state().enemies[0].statuses ==
          StatusPoints{.bleed = 3, .exposed = 2});
    CHECK(fight.state().statuses == StatusPoints{.might = 2});
    CHECK(fight.state().guard == 3);
    CHECK(fight.state().stamina == 2);

    takeBackLast(fight);
    checkAsKept(fight, exposed);
    CHECK(fight.state().enemies[0].health == 24);
    CHECK(fight.state().enemies[0].statuses == StatusPoints{.exposed = 2});
    CHECK(fight.state().guard == 2);
    takeBackLast(fight);
    checkAsKept(fight, cried);
    CHECK(fight.state().enemies[0].statuses == StatusPoints{});
    takeBackLast(fight);
    checkAsKept(fight, geared);
    CHECK(fight.state().statuses == StatusPoints{});
    CHECK(fight.state().guard == 0);
    takeBackLast(fight);
    checkAsKept(fight, start);
    CHECK(fight.state().inPlay.empty());
    CHECK(fight.state().hand.front() == Card{"tally", 0});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A take-back revives the enemies a card killed, and sends away "
          "those it called")
{
    // Bait deals the husk 9, which kills it, so the Drip Bat beside it
    // frenzies, with 2 Might, and then it calls a Rat, with 6 health, at
    // place 2. Taking it back brings the husk back with its 3 health, and
    // the Rat goes, with the Bat's Might
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup = setupWith(
        {"bait", "heavy_hammer", "brace", "brace", "brace"},
        {"drip_bat", "husk"});
    Fight fight(catalog, setup);
    const std::vector<Event> baited = tryOut(fight, Choice::play(0, 1));
    CHECK(eventTexts(baited, {EventKind::Died, EventKind::StatusChanged,
                              EventKind::Arrived}) ==
          Texts{"Died @1", "StatusChanged @0 might 2", "Arrived @2 6"});
    REQUIRE(fight.state().enemies.size() == 2);
    CHECK(fight.state().enemies[1].health == 3);
    CHECK(fight.state().enemies[0].statuses == StatusPoints{});

    // Heavy Hammer kills the Bat, with its 10 health, and its Swoop with
    // it. Taken back, the Bat has its health and its plan, and shows it
    REQUIRE(plansOf(fight) == Plans{"swoop", ""});
    const std::vector<Event> hammered = tryOut(fight, Choice::play(1, 0));
    CHECK(eventTexts(hammered, {EventKind::Damaged, EventKind::Died}) ==
          Texts{"Damaged @0 10", "Died @0"});
    CHECK(plansOf(fight) == Plans{"swoop", ""});
    CHECK(fight.state().enemies[0].health == 10);
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 3, .move = "swoop"});

    // The Bait played again calls the same Rat to the same place
    CHECK(sameEvents(choose(fight, Choice::play(0, 1)), baited));
    CHECK(fight.state().enemies.size() == 3);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A card that draws, uses a random number or raises the Light stays")
{
    // Each is played first, against the Pale Crawler, and can't be taken
    // back, so the fight stays as the card left it. Rummage draws the one
    // card in the draw pile; Thrown Rock picks its enemy at random, though
    // there's only one; Lamp Oil gains 3 Light; and Floodlight sets it to 10
    struct Stays
    {
        std::string card;
        TakeBackReason reason;
        std::string text;
    };
    const Catalog catalog = chapter14Catalog();
    for (const Stays& stays :
         {Stays{"rummage", TakeBackReason::DrewCard, "Rummage drew a card."},
          Stays{"thrown_rock", TakeBackReason::UsedRandomNumber,
                "Thrown Rock left something to chance."},
          Stays{"lamp_oil", TakeBackReason::RaisedLight,
                "Lamp Oil raised the Light."},
          Stays{"floodlight", TakeBackReason::RaisedLight,
                "Floodlight raised the Light."}})
    {
        CAPTURE(stays.card);
        Fight fight(catalog,
                    setupWith(cardThenBraces(stays.card), {"pale_crawler"}));
        REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
        checkRefused(fight, stays.reason, Card{stays.card, 0}, stays.text);
    }

    // Trim the Wick raises the Light and then draws, so it drew a card. The
    // Pick Swing before it can't be taken back now, but a Brace after it can
    Fight fight(catalog, setupWith({"pick_swing", "trim_the_wick", "brace",
                                    "brace", "brace", "brace"},
                                   {"pale_crawler"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.state().light == 7);
    CHECK(fight.state().hand.back() == Card{"brace", 5});
    tryOut(fight, Choice::play(0, NO_TARGET));
    checkRefused(fight, TakeBackReason::DrewCard, Card{"trim_the_wick", 1},
                 "Trim the Wick drew a card.");
    CHECK(fight.state().enemies[0].health == 19);
    CHECK(fight.choices() == std::vector<Choice>{Choice::play(0, 0),
                                                 Choice::play(0, NO_TARGET)});
}

TEST_CASE("Whatever in a card's play shows something new, the card is named")
{
    // The Echo Shell gains 1 Light whenever a card is played, and the
    // Glowworm whenever it's hurt, so a Pick Swing raised the Light. The Up
    // Charm gains 1 whenever it changes, so Snuff, which loses 2, raised it
    const Catalog catalog = chapter14Catalog();
    Fight shell(catalog, setupWithFinds(cardThenBraces("pick_swing"),
                                        {"pale_crawler"}, {"echo_shell"}));
    REQUIRE(shell.apply(Choice::play(0, 0)));
    checkRefused(shell, TakeBackReason::RaisedLight, Card{"pick_swing", 0},
                 "Pick Swing raised the Light.");
    Fight worm(catalog, setupWith(cardThenBraces("pick_swing"), {"glowworm"}));
    REQUIRE(worm.apply(Choice::play(0, 0)));
    CHECK(worm.state().light == 7);
    checkRefused(worm, TakeBackReason::RaisedLight, Card{"pick_swing", 0},
                 "Pick Swing raised the Light.");
    Fight charm(catalog, setupWithFinds(cardThenBraces("snuff"),
                                        {"pale_crawler"}, {"up_charm"}));
    REQUIRE(charm.apply(Choice::play(0, NO_TARGET)));
    CHECK(charm.state().light == 5);
    checkRefused(charm, TakeBackReason::RaisedLight, Card{"snuff", 0},
                 "Snuff raised the Light.");

    // Where a play does more than one, the reason is the first of these:
    // drew, used a random number, raised the Light. Thrown Rock with the
    // Echo Shell left something to chance
    Fight rock(catalog, setupWithFinds(cardThenBraces("thrown_rock"),
                                       {"pale_crawler"}, {"echo_shell"}));
    REQUIRE(rock.apply(Choice::play(0, NO_TARGET)));
    CHECK(rock.state().light == 7);
    checkRefused(rock, TakeBackReason::UsedRandomNumber,
                 Card{"thrown_rock", 0},
                 "Thrown Rock left something to chance.");

    // A Rummage given, after three Braces, draws the last card of the draw
    // pile, and then the three Braces, shuffled, refill it. It drew a card
    FightSetup shuffled = setupWith(copies("brace", 6), {"pale_crawler"});
    shuffled.shuffleDeck = true;
    Fight refill(catalog, shuffled);
    REQUIRE(refill.apply(Choice::giveCard("rummage")));
    for (int brace = 0; brace < 3; ++brace)
    {
        REQUIRE(refill.apply(Choice::play(0, NO_TARGET)));
    }
    CHECK(eventTexts(choose(refill, Choice::play(2, NO_TARGET)),
                     {EventKind::DrawPileRefilled, EventKind::Shuffled}) ==
          Texts{"DrawPileRefilled 3", "Shuffled 3"});
    checkRefused(refill, TakeBackReason::DrewCard, Card{"rummage", 6},
                 "Rummage drew a card.");
}

TEST_CASE("What happened is what counts, and a Light that falls goes back")
{
    // Rummage draws from two empty piles, so it draws nothing; Dark Throw
    // hits a random enemy only in the Dark, so at 6 it draws no number; and
    // at 10, Brighten and Floodlight raise nothing. Each can be taken back
    const Catalog catalog = chapter14Catalog();
    Fight empty(catalog, setupWith({"rummage", "brace", "brace", "brace",
                                    "brace"},
                                   {"pale_crawler"}));
    CHECK(eventTexts(tryOut(empty, Choice::play(0, NO_TARGET)),
                     {EventKind::Drew}).empty());
    Fight unlit(catalog,
                setupWith(cardThenBraces("dark_throw"), {"pale_crawler"}));
    CHECK(eventTexts(tryOut(unlit, Choice::play(0, NO_TARGET)),
                     {EventKind::Damaged}).empty());
    FightSetup bright = setupWith(
        {"brighten", "floodlight", "brace", "brace", "brace"},
        {"pale_crawler"});
    bright.light = 10;
    Fight full(catalog, bright);
    CHECK(eventTexts(tryOut(full, Choice::play(0, NO_TARGET)),
                     {EventKind::LightChanged}).empty());
    CHECK(eventTexts(tryOut(full, Choice::play(1, NO_TARGET)),
                     {EventKind::LightChanged}).empty());

    // Gust takes the Light from 6 to 3, which wakes the Glowstone, for 5
    // Guard. Douse puts it out and gives 2 Stamina, so the Crawler's Bite
    // no longer shows. Taken back, each puts all of that back
    const FightSetup setup = setupWithFinds(
        {"gust", "douse", "brace", "brace", "brace"}, {"pale_crawler"},
        {"glowstone"});
    Fight dim(catalog, setup);
    CHECK(eventTexts(tryOut(dim, Choice::play(0, NO_TARGET)),
                     {EventKind::LightChanged, EventKind::GuardGained}) ==
          Texts{"LightChanged -3", "GuardGained 5"});
    CHECK(dim.state().guard == 0);
    REQUIRE(dim.apply(Choice::play(1, NO_TARGET)));
    CHECK(dim.state().light == 0);
    CHECK(dim.state().stamina == 5);
    CHECK(dim.seenIntention(0) == Intention{.acts = true});
    takeBackLast(dim);
    CHECK(dim.state().light == 6);
    CHECK(dim.state().stamina == 3);
    CHECK(dim.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 6, .move = "bite"});
    checkEventsAddUp(dim, setup);
}

TEST_CASE("Ending the turn is final, and so is everything before it")
{
    // A Pick Swing in the first turn stays once the turn ends. In the
    // second, whose hand is Brace, Brace, Pick Swing, Pick Swing and Brace,
    // only what's played in it can be taken back
    const Catalog catalog = chapter14Catalog();
    Fight fight(catalog, setupWith(mixedDeck(), {"pale_crawler"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.state().turn == 2);
    checkNothingThisTurn(fight);
    REQUIRE(fight.apply(Choice::play(2, 0)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.state().enemies[0].health == 14);
    takeBackLast(fight);
    takeBackLast(fight);
    checkNothingThisTurn(fight);
    CHECK(fight.state().enemies[0].health == 19);
    CHECK(fight.choices() ==
          std::vector<Choice>{Choice::play(0, 0), Choice::endTurn()});
}

TEST_CASE("A won or lost fight is final")
{
    // A Pick Swing kills the husk, with its 3 health, and wins
    const Catalog catalog = chapter14Catalog();
    Fight won(catalog, setupWith(cardThenBraces("pick_swing"), {"husk"}));
    REQUIRE(won.apply(Choice::play(0, 0)));
    CHECK(won.state().won);
    checkOver(won);

    // Blood Oath deals the hero 10, which loses the fight from 10 health,
    // and so does the Crawler's Bite of 6 at the turn's end, from 1
    Fight lost(catalog,
               setupWith(cardThenBraces("blood_oath"), {"pale_crawler"}));
    REQUIRE(lost.apply(Choice::setHealth(10, NO_TARGET)));
    REQUIRE(lost.apply(Choice::play(0, NO_TARGET)));
    CHECK_FALSE(lost.state().won);
    checkOver(lost);
    Fight bitten(catalog,
                 setupWith(cardThenBraces("pick_swing"), {"pale_crawler"}));
    REQUIRE(bitten.apply(Choice::setHealth(1, NO_TARGET)));
    REQUIRE(bitten.apply(Choice::endTurn()));
    checkOver(bitten);

    // With the Lucky Carabiner, the hero lives on at 1, and the find
    // breaks. That can be taken back: the find is whole again, at 10 health
    Fight saved(catalog, setupWithFinds(cardThenBraces("blood_oath"),
                                        {"pale_crawler"},
                                        {"lucky_carabiner"}));
    REQUIRE(saved.apply(Choice::setHealth(10, NO_TARGET)));
    CHECK(eventTexts(tryOut(saved, Choice::play(0, NO_TARGET)),
                     {EventKind::FindBroke}) == Texts{"FindBroke 0"});
    CHECK(saved.state().health == 10);
    CHECK(saved.state().finds ==
          std::vector<Find>{{"lucky_carabiner", false}});
}

TEST_CASE("A dev command can be taken back too, since it shows nothing new")
{
    // The mixed deck's 12 cards are numbered 0 to 11, so a card given is
    // numbered 12, and given again after a take-back, it's 12 again
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup = setupWith(mixedDeck(), {"pale_crawler"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(tryOut(fight, Choice::giveCard("heavy_hammer"))) ==
          Texts{"CardAdded heavy_hammer#12 hand"});
    CHECK(eventTexts(tryOut(fight, Choice::setHealth(20, NO_TARGET))) ==
          Texts{"HealthSet 20"});
    CHECK(eventTexts(tryOut(fight, Choice::setHealth(5, 0))) ==
          Texts{"HealthSet @0 5"});
    CHECK(eventTexts(choose(fight, Choice::giveCard("brace"))) ==
          Texts{"CardAdded brace#12 hand"});
    checkEventsAddUp(fight, setup);

    // One made after a card that drew can be taken back, but not the card
    Fight trimmed(catalog,
                  setupWith(cardThenBraces("trim_the_wick"), {"pale_crawler"}));
    REQUIRE(trimmed.apply(Choice::play(0, NO_TARGET)));
    tryOut(trimmed, Choice::setHealth(20, NO_TARGET));
    checkRefused(trimmed, TakeBackReason::DrewCard,
                 Card{"trim_the_wick", 0}, "Trim the Wick drew a card.");
}

TEST_CASE("A record holds only the choices that stand, and replays to them")
{
    // Choices taken back on the way leave no mark: the record holds the
    // first Pick Swing, the end of the turn and the simple player's choices
    // after, and replaying it, from its text too, gives the same fight
    const Catalog catalog = chapter14Catalog();
    const FightSetup setup = setupWith(mixedDeck(), {"pale_crawler"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    tryOut(fight, Choice::play(0, NO_TARGET));
    tryOut(fight, Choice::play(1, 0));
    tryOut(fight, Choice::giveCard("heavy_hammer"));
    REQUIRE(fight.apply(Choice::endTurn()));
    tryOut(fight, Choice::play(0, NO_TARGET));
    playSimply(fight);
    REQUIRE(fight.state().over);
    const Record record = recordOf(fight);
    REQUIRE(record.choices.size() > 2);
    CHECK(record.choices[0] == Choice::play(0, 0));
    CHECK(record.choices[1] == Choice::endTurn());

    Fight plain(catalog, setup);
    REQUIRE(plain.apply(Choice::play(0, 0)));
    REQUIRE(plain.apply(Choice::endTurn()));
    playSimply(plain);
    CHECK(plain.choices() == fight.choices());
    CHECK(plain.hash() == fight.hash());

    const std::optional<Record> read = Record::fromText(record.toText());
    REQUIRE(read.has_value());
    CHECK(*read == record);
    Fight replayed(catalog, setup);
    CHECK(replay(replayed, *read));
    CHECK(replayed.hash() == fight.hash());
    CHECK(replayed.state().describe() == fight.state().describe());
    CHECK(sameEvents(replayed.events(), fight.events()));
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The first fight, with every card tried out first, keeps its hash")
{
    // The golden first fight, as playSimply() plays it, made again one
    // choice at a time, with each card that can be taken back played,
    // taken back and played again, still has the golden record's hash
    const Catalog catalog = starterCatalog();
    Fight plain(catalog, firstFight());
    playSimply(plain);
    Fight tried(catalog, firstFight());
    int takenBack = 0;
    for (const Choice& choice : plain.choices())
    {
        REQUIRE(tried.apply(choice));
        if (choice.kind == ChoiceKind::Play && tried.canTakeBack())
        {
            REQUIRE(tried.takeBack());
            REQUIRE(tried.apply(choice));
            ++takenBack;
        }
    }
    CHECK(takenBack > 0);
    CHECK(tried.choices() == plain.choices());
    CHECK(sameEvents(tried.events(), plain.events()));
    const std::string golden =
        readText(std::string(RECORDS_DIR) + "/first_fight.hash");
    CHECK(hexOf(tried.hash()) == golden.substr(0, 16));
}
