// The bot builder's own tests of the bot's rules as Chapter 28 changed them,
// beside the contract's in contracts/Chapter28BotTests.cpp, as docs/BOT.md
// says: the cases its tests don't reach, a lamp put out by a ChangeLight,
// the Dark's cost counted from the cheapest card it darkens for, a draw
// with Stamina to spare, a card for the Light or a draw aimed at the enemy
// nearest death, Gear bought at a trader, a rarer card mended before a
// dearer one, and the real data's Trim the Wick played for its draw,
// but not, from Round 3, when it would draw back only the other, and from
// Part 5's review a card that gains a Light and loses it again, which
// raises nothing, in a fight and in a whole run.
#include <optional>  // std::optional, for a record read from text
#include <string>    // std::string, for card ids
#include <utility>   // std::pair, for the made-up jabs
#include <vector>    // std::vector, for hands, decks and legal Choices
#include "doctest/doctest.h"
#include "bot/Bot.h"
#include "content/Load.h"
#include "rules/Card.h"
#include "rules/Choice.h"
#include "rules/Effect.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "rules/RunView.h"
#include "rules/View.h"
#include "../contracts/Chapter25Helpers.h"
#include "../contracts/Chapter26Helpers.h"
#include "../contracts/Chapter28Helpers.h"
#include "../contracts/DataHelpers.h"

using namespace rules;

namespace
{

// chapter28Catalog(), with three more made-up cards: Dark Smash (3: deal
// 15 damage in the Dark), Odd Blow (1, uncommon: deal 6 damage) and Dark
// Douse (1: set the Light to 0, then deal 6 damage in the Dark)
Catalog moreCards()
{
    Catalog catalog = chapter28Catalog();
    CardDef darkDouse;
    darkDouse.id = "dark_douse";
    darkDouse.name = "dark_douse";
    darkDouse.kind = CardKind::Attack;
    darkDouse.cost = 1;
    Effect douse{EffectKind::SetLight, 0, 1, Target::Self};
    Effect stab{EffectKind::Damage, 6, 1, Target::Chosen};
    stab.condition = Condition::InDark;
    darkDouse.effects = {douse, stab};
    catalog.cards[darkDouse.id] = darkDouse;

    CardDef darkSmash;
    darkSmash.id = "dark_smash";
    darkSmash.name = "dark_smash";
    darkSmash.kind = CardKind::Attack;
    darkSmash.cost = 3;
    Effect smash{EffectKind::Damage, 15, 1, Target::Chosen};
    smash.condition = Condition::InDark;
    darkSmash.effects = {smash};
    catalog.cards[darkSmash.id] = darkSmash;

    CardDef oddBlow;
    oddBlow.id = "odd_blow";
    oddBlow.name = "odd_blow";
    oddBlow.kind = CardKind::Attack;
    oddBlow.rarity = Rarity::Uncommon;
    oddBlow.cost = 1;
    oddBlow.effects = {Effect{EffectKind::Damage, 6, 1, Target::Chosen}};
    catalog.cards[oddBlow.id] = oddBlow;

    // Lamp Jab and Look Jab, each an attack that needs a target, the one
    // for the Light it gains, the other for the card it draws
    for (const auto& [id, extra] :
         {std::pair{"lamp_jab", Effect{EffectKind::ChangeLight, 1, 1,
                                       Target::Self}},
          std::pair{"look_jab", Effect{EffectKind::Draw, 1, 1,
                                       Target::Self}}})
    {
        CardDef jab;
        jab.id = id;
        jab.name = id;
        jab.kind = CardKind::Attack;
        jab.cost = 1;
        jab.effects = {Effect{EffectKind::Damage, 2, 1, Target::Chosen},
                       extra};
        catalog.cards[jab.id] = jab;
    }
    return catalog;
}

// The made-up catalog of these tests
const Catalog& cards()
{
    static const Catalog catalog = moreCards();
    return catalog;
}

// What the bot plays in this fight, from the Choices it allows
Choice playsIn(const FightView& view)
{
    return bot::chooseInFight(view, legalIn(view, cards()), cards());
}

// A fight against an ogre that will guard, so nothing is coming, with this
// hand, at this Light
FightView handAt(const std::vector<std::string>& hand, int light)
{
    return atLight(
        fightWith(hand, {seen("ogre", 30, Intention{MoveKind::Guard, 5})}),
        light);
}

}

TEST_CASE("ready puts the lamp out with a ChangeLight that takes all the "
          "Light there is, and not with one that leaves some")
{
    // Dim Peek takes 1 Light, so it puts the lamp out at 1, and Night Blow
    // hits in the Dark
    CHECK(playsIn(handAt({"dim_peek", "night_blow"}, 1)) ==
          Choice::play(0, NO_TARGET));
    CHECK(playsIn(handAt({"dim_peek", "night_blow"}, 2)) ==
          Choice::endTurn());
}

TEST_CASE("ready raises the Light in the Dark too, with no card that's "
          "stronger there")
{
    CHECK(playsIn(handAt({"swing", "oil"}, 0)) == Choice::play(1, NO_TARGET));
}

TEST_CASE("ready puts the lamp out only when the cheapest card stronger in "
          "the Dark can still be paid for after it")
{
    FightView view = handAt({"lights", "dark_smash", "night_blow"}, 6);
    view.stamina = 2;
    CHECK(playsIn(view) == Choice::play(0, NO_TARGET));

    // With only the Dark Smash, Lights and it cost 4, more than the 3 there is
    CHECK(playsIn(handAt({"lights", "dark_smash"}, 6)) == Choice::endTurn());
}

TEST_CASE("ready counts a card that puts the lamp out and is stronger in "
          "the Dark itself among the cards it darkens for")
{
    // Dark Douse is the only card in the hand stronger in the Dark, so it
    // and its own cost, 1 and 1, must be at most the Stamina
    FightView view = handAt({"swing", "dark_douse"}, 6);
    CHECK(playsIn(view) == Choice::play(1, 0));
    view.stamina = 1;
    CHECK(playsIn(view) == Choice::play(0, 0));
}

TEST_CASE("ready draws with a card that costs less than the Stamina, so "
          "some is left")
{
    FightView view = handAt({"swing", "scout"}, 6);
    view.drawPile = {Card{"ward", 9}};
    view.stamina = 2;
    CHECK(playsIn(view) == Choice::play(1, NO_TARGET));
}

TEST_CASE("ready aims a card it plays for the Light or a draw at the enemy "
          "nearest death")
{
    // Two ogres that will guard, the right one nearer death, so nothing is
    // coming, and neither jab finishes either
    const FightView two = fightWith(
        {"lamp_jab", "look_jab"},
        {seen("ogre", 30, Intention{MoveKind::Guard, 5}),
         seen("ogre", 10, Intention{MoveKind::Guard, 5})});
    CHECK(playsIn(atLight(two, 3)) == Choice::play(0, 1));
    FightView draw = atLight(two, 6);
    draw.drawPile = {Card{"ward", 9}};
    CHECK(playsIn(draw) == Choice::play(1, 1));
}

TEST_CASE("lean buys only Gear that acts as each turn starts at a trader")
{
    RunView view = runIn(RunPhase::Trader, {"swing", "ward"});
    view.stock.cards = {Ware{"trumpet", 40}, Ware{"rig", 50}};
    const std::vector<Choice> legal = {Choice::moveOn(), Choice::buyCard(0),
                                       Choice::buyCard(1)};
    CHECK(bot::chooseInRun(view, legal, cards()) == Choice::buyCard(1));
}

TEST_CASE("camp mends a rarer card before a dearer one, and only a card it "
          "may mend")
{
    const std::vector<Choice> legal = {Choice::rest(), Choice::mend(0),
                                       Choice::mend(1), Choice::trim()};
    const RunView odd = runIn(RunPhase::Camp, {"dear_blow", "odd_blow"});
    CHECK(bot::chooseInRun(odd, legal, cards()) == Choice::mend(1));

    // The Rare Blow can't be mended here, so the starting card is passed
    // over for the lamp
    const RunView rare = runIn(RunPhase::Camp, {"pick", "rare_blow"});
    CHECK(bot::chooseInRun(rare, {Choice::rest(), Choice::mend(0),
                                  Choice::trim()},
                           cards()) == Choice::trim());
}

TEST_CASE("With the real data, the bot plays Trim the Wick for its draw "
          "before it strikes")
{
    const Catalog& catalog = realData().catalog;
    FightView view = viewOf({met("pale_crawler", Intention{})});
    view.hand = {Card{"pick_swing", 0}, Card{"trim_the_wick", 1}};
    view.drawPile = {Card{"brace", 2}};
    CHECK(bot::chooseInFight(view, legalIn(view, catalog), catalog) ==
          Choice::play(1, NO_TARGET));
    view.drawPile.clear();
    CHECK(bot::chooseInFight(view, legalIn(view, catalog), catalog) ==
          Choice::play(0, 0));
}

TEST_CASE("With the real data, the bot ends the turn rather than play a "
          "Trim the Wick that draws back only the other")
{
    // Round 3's shortest endless run, from seed 18190: two Limelights given
    // draw the whole deck against three Dust Beetles, a Pick Swing spends
    // the last Stamina, and a Trim the Wick shuffles it back, so the other
    // Trim the Wick is all that's left to draw, at Light 10
    const content::Content& data = realData();
    const Record head{RULES_VERSION, 18190, {}, true, data.fingerprint};
    const std::optional<Record> record = Record::fromText(
        head.toText() + "path 2\ngive limelight\nplay 5\ngive limelight\n"
                        "play 8\nplay 2 0\nplay 2\nplay 6\nplay 8\n");
    REQUIRE(record.has_value());
    Run run(data.catalog, runSetup(record->seed));
    REQUIRE(replay(run, *record));
    REQUIRE(run.fight() != nullptr);
    const FightView view = run.fight()->view();
    REQUIRE(view.drawPile.empty());
    REQUIRE(view.discardPile.size() == 1);
    REQUIRE(view.discardPile[0].id == "trim_the_wick");
    REQUIRE(view.hand[8].id == "trim_the_wick");
    const std::vector<Choice> legal = run.allowed();
    REQUIRE(legal == std::vector<Choice>{Choice::endTurn(),
                                         Choice::play(8, NO_TARGET)});

    // Playing it would only make the same fight again, so the bot ends the
    // turn, as a person would
    CHECK(bot::chooseInFight(view, legal, data.catalog) == Choice::endTurn());
}

namespace
{

// Flicker, a made-up card for a copy of the real data, from Part 5's
// review: a skill that costs 0, gains 1 Light, loses it again and draws a
// card, so two of them could take turns in the hand for ever
const char* const FLICKER =
    "{\"id\": \"flicker\", \"name\": \"Flicker\", \"kind\": \"skill\", "
    "\"rarity\": \"starter\", \"cost\": 0, "
    "\"text\": \"Gain 1 Light, lose 1 Light, then draw a card\", "
    "\"effects\": [{\"do\": \"change_light\", \"amount\": 1}, "
    "{\"do\": \"change_light\", \"amount\": -1}, "
    "{\"do\": \"draw\", \"amount\": 1}]}";

}

TEST_CASE("With a copy of the data, the bot plays no card for the Light "
          "that gains a Light and loses it again")
{
    // The review's small case: at Light 2, one Flicker in the hand, the
    // other alone in the discard pile and no draw pile, so playing it would
    // only swap the two and leave the Light as it was. At 9, the light
    // rule, which counts the same, doesn't play it either
    const content::Content data = loadWithCard(FLICKER);
    REQUIRE(data.problems.empty());
    for (const int light : {2, 9})
    {
        CAPTURE(light);
        FightView view = atLight(viewOf({met("pale_crawler", Intention{})}),
                                 light);
        view.hand = {Card{"flicker", 0}};
        view.drawPile.clear();
        view.discardPile = {Card{"flicker", 1}};
        const std::vector<Choice> legal = legalIn(view, data.catalog);
        REQUIRE(legal == std::vector<Choice>{Choice::endTurn(),
                                             Choice::play(0, NO_TARGET)});
        CHECK(bot::chooseInFight(view, legal, data.catalog) ==
              Choice::endTurn());
    }
}

TEST_CASE("With a copy of the data that starts with two Flickers, the "
          "bot's run ends, and isn't stopped")
{
    const std::string data = freshFolder("bot_flicker_data") + "/data";
    writeFile(data, "cards.json", withFirst(dataText("cards.json"), FLICKER));
    for (const char* file : {"enemies.json", "finds.json", "encounters.json",
                             "discoveries.json"})
    {
        writeFile(data, file, dataText(file));
    }
    writeFile(data, "tuning.json",
              "{\n  \"startingHealth\": 50,\n"
              "  \"startingDeck\": [\"flicker\", \"flicker\"]\n}\n");
    const std::string folder = freshFolder("bot_flicker");
    const Checked checked = runBatch("1 1 \"" + folder + "\" --data \"" +
                                         data + "\"",
                                     folder + ".txt");
    CAPTURE(checked.said);
    CHECK(checked.code == 0);
    CHECK_FALSE(saidLine(checked, "Run 1 was stopped"));
    CHECK(fileText(folder + "/runs.txt").rfind("1 lost 1 ", 0) == 0);
}
