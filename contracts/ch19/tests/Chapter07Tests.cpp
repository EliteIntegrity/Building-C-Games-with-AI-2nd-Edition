// Chapter 7's tests: random numbers, the whole fight, the lamp, and records
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "rules/Record.h"
#include <algorithm>   // std::count, for counting cards in a deck
#include <fstream>     // std::ifstream and std::ofstream, for the golden files
#include <sstream>     // std::stringstream, for reading a whole file

using namespace rules;

// Random numbers

TEST_CASE("The same seed gives the same numbers")
{
    Rng first(42);
    Rng second(42);
    for (int i = 0; i < 100; ++i)
    {
        CHECK(first.range(0, 999) == second.range(0, 999));
    }
}

TEST_CASE("range() stays within its bounds and reaches both ends")
{
    Rng rng(7);
    bool seen[7] = {};
    for (int i = 0; i < 10000; ++i)
    {
        int number = rng.range(1, 6);
        REQUIRE(number >= 1);
        REQUIRE(number <= 6);
        seen[number] = true;
    }
    for (int number = 1; number <= 6; ++number)
    {
        CHECK(seen[number]);
    }
}

// These exact numbers are the same on every computer and in every browser.
// If yours differ, compare your Rng.cpp with the book's
TEST_CASE("Rng gives exactly these numbers")
{
    Rng rng(42);
    int expected[] = {43, 68, 77, 15, 27, 36, 21, 25};
    for (int number : expected)
    {
        CHECK(rng.range(1, 100) == number);
    }
}

TEST_CASE("shuffle() gives exactly this order")
{
    Rng rng(42);
    std::vector<int> items = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    rng.shuffle(items);
    CHECK(items == std::vector<int>{2, 4, 10, 8, 7, 1, 9, 5, 6, 3});
}

TEST_CASE("Each stream has its own seed")
{
    CHECK(streamSeed(42, Stream::Shuffles) == 321366731u);
    CHECK(streamSeed(42, Stream::Map) == 939911724u);
    CHECK(streamSeed(43, Stream::Shuffles) == 1793315657u);
}

// The starting catalog

TEST_CASE("Trim the Wick, the starting deck and the Pale Crawler are as "
          "designed")
{
    Catalog catalog = starterCatalog();

    const CardDef* trim = catalog.findCard("trim_the_wick");
    REQUIRE(trim != nullptr);
    CHECK(trim->kind == CardKind::Skill);
    CHECK(trim->cost == 0);
    REQUIRE(trim->effects.size() == 2);
    CHECK(trim->effects[0].kind == EffectKind::ChangeLight);
    CHECK(trim->effects[0].amount == 1);
    CHECK(trim->effects[1].kind == EffectKind::Draw);
    CHECK(trim->effects[1].amount == 1);

    std::vector<std::string> deck = starterDeck();
    CHECK(deck.size() == 10);
    CHECK(std::count(deck.begin(), deck.end(), "pick_swing") == 4);
    CHECK(std::count(deck.begin(), deck.end(), "brace") == 4);
    CHECK(std::count(deck.begin(), deck.end(), "trim_the_wick") == 2);

    const EnemyDef* crawler = catalog.findEnemy("pale_crawler");
    REQUIRE(crawler != nullptr);
    CHECK(crawler->health == 24);
    CHECK(crawler->pattern ==
          std::vector<std::string>{"bite", "bite", "hunker"});
    const MoveDef* bite = findMove(*crawler, "bite");
    REQUIRE(bite != nullptr);
    CHECK(bite->kind == MoveKind::Attack);
    REQUIRE(bite->effects.size() == 1);
    CHECK(bite->effects[0].kind == EffectKind::Damage);
    CHECK(bite->effects[0].amount == 6);
    CHECK(bite->effects[0].target == Target::Hero);
    const MoveDef* hunker = findMove(*crawler, "hunker");
    REQUIRE(hunker != nullptr);
    CHECK(hunker->kind == MoveKind::Guard);
    REQUIRE(hunker->effects.size() == 1);
    CHECK(hunker->effects[0].kind == EffectKind::Guard);
    CHECK(hunker->effects[0].amount == 8);
    CHECK(hunker->effects[0].target == Target::Self);
}

// The fight

TEST_CASE("A fight starts with 5 cards drawn, 3 Stamina and the lamp at 6")
{
    Catalog catalog = starterCatalog();
    Fight fight(catalog, firstFight());

    CHECK(fight.state().turn == 1);
    CHECK(fight.state().hand.size() == 5);
    CHECK(fight.state().drawPile.size() == 5);
    CHECK(fight.state().stamina == 3);
    CHECK(fight.state().light == 6);
    REQUIRE(fight.state().enemies.size() == 1);
    CHECK(fight.state().enemies[0].health == 24);
}

TEST_CASE("The same seed deals the same hand and plays the same fight")
{
    Catalog catalog = starterCatalog();
    Fight first(catalog, firstFight());
    Fight second(catalog, firstFight());
    CHECK(idsOf(first.state().hand) == idsOf(second.state().hand));

    playSimply(first);
    playSimply(second);
    CHECK(first.state().over);
    CHECK(first.describe() == second.describe());
    CHECK(first.hash() == second.hash());
}

TEST_CASE("When the draw pile runs out, the discard pile is shuffled into it")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("brace", 7)));
    CHECK(fight.state().drawPile.size() == 2);

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().hand.size() == 5);
    CHECK(fight.state().drawPile.size() == 2);
    CHECK(fight.state().discardPile.empty());
    const Event* shuffled = lastEvent(fight, EventKind::Shuffled);
    REQUIRE(shuffled != nullptr);
    CHECK(shuffled->amount == 5);
}

TEST_CASE("Trim the Wick raises the Light by 1 and draws a card")
{
    Catalog catalog = testCatalog();
    std::vector<std::string> deck = {"trim_the_wick"};
    for (const std::string& id : copies("brace", 9))
    {
        deck.push_back(id);
    }
    Fight fight(catalog, setupWith(deck));

    REQUIRE(fight.apply(Choice::play(0)));
    CHECK(fight.state().light == 7);
    CHECK(fight.state().hand.size() == 5);
    CHECK(fight.state().stamina == 3);
    const Event* changed = lastEvent(fight, EventKind::LightChanged);
    REQUIRE(changed != nullptr);
    CHECK(changed->amount == 7);
}

TEST_CASE("The Light never goes above 10")
{
    Catalog catalog = testCatalog();
    FightSetup setup = setupWith({"trim_the_wick", "brace", "brace", "brace",
                                  "brace", "brace"});
    setup.light = 10;
    Fight fight(catalog, setup);

    REQUIRE(fight.apply(Choice::play(0)));
    CHECK(fight.state().light == 10);
}

TEST_CASE("The lamp burns 1 Light at the start of each turn after the first")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10)));

    for (int turn = 1; turn <= 8; ++turn)
    {
        CHECK(fight.state().turn == turn);
        CHECK(fight.state().light == std::max(0, 7 - turn));
        REQUIRE(fight.apply(Choice::endTurn()));
    }
}

TEST_CASE("What you can see of an intention follows the Light")
{
    Catalog catalog = starterCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"pale_crawler"});

    setup.light = 4;
    Fight bright(catalog, setup);
    CHECK(bright.visibility() == Visibility::Bright);
    Intention seen = bright.seenIntention(0);
    CHECK(seen.seen == Visibility::Bright);
    CHECK(seen.kind == MoveKind::Attack);
    CHECK(seen.amount == 6);
    CHECK(seen.times == 1);

    setup.light = 3;
    Fight dim(catalog, setup);
    CHECK(dim.visibility() == Visibility::Dim);
    seen = dim.seenIntention(0);
    CHECK(seen.seen == Visibility::Dim);
    CHECK(seen.kind == MoveKind::Attack);
    CHECK(seen.amount == 0);
    CHECK(seen.times == 0);

    setup.light = 0;
    Fight dark(catalog, setup);
    CHECK(dark.visibility() == Visibility::Dark);
    CHECK(dark.seenIntention(0).seen == Visibility::Dark);
}

TEST_CASE("The View shows what the player can see")
{
    Catalog catalog = starterCatalog();
    Fight fight(catalog, firstFight());
    REQUIRE(fight.apply(Choice::endTurn()));
    FightView view = fight.view();
    const FightState& state = fight.state();

    CHECK(view.health == state.health);
    CHECK(view.maxHealth == state.maxHealth);
    CHECK(view.guard == state.guard);
    CHECK(view.stamina == state.stamina);
    CHECK(view.light == state.light);
    CHECK(view.turn == state.turn);
    CHECK(view.over == state.over);
    CHECK(view.visibility == fight.visibility());
    CHECK(view.hand == state.hand);
    CHECK(view.discardPile == state.discardPile);
    REQUIRE(view.enemies.size() == state.enemies.size());
    CHECK(view.enemies[0].id == state.enemies[0].id);
    CHECK(view.enemies[0].health == state.enemies[0].health);
    CHECK(view.enemies[0].guard == state.enemies[0].guard);
}

TEST_CASE("The View hides the draw pile's order")
{
    Catalog catalog = testCatalog();
    std::vector<std::string> deck = copies("pick_swing", 5);
    deck.push_back("trim_the_wick");
    deck.push_back("brace");
    deck.push_back("trim_the_wick");
    deck.push_back("brace");
    Fight fight(catalog, setupWith(deck));

    CHECK(idsOf(fight.state().drawPile) ==
          std::vector<std::string>{"trim_the_wick", "brace",
                                   "trim_the_wick", "brace"});
    std::vector<Card> pile = fight.view().drawPile;
    CHECK(idsOf(pile) == std::vector<std::string>{"brace", "brace",
                                                  "trim_the_wick",
                                                  "trim_the_wick"});
    REQUIRE(pile.size() == 4);
    CHECK(pile[0].number < pile[1].number);
    CHECK(pile[2].number < pile[3].number);
}

TEST_CASE("The View's intentions follow the Light")
{
    Catalog catalog = starterCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"pale_crawler"});

    for (int light : {4, 3, 0})
    {
        setup.light = light;
        Fight fight(catalog, setup);
        Intention seen = fight.seenIntention(0);
        Intention shown = fight.view().enemies[0].intention;
        CHECK(shown.seen == seen.seen);
        CHECK(shown.kind == seen.kind);
        CHECK(shown.amount == seen.amount);
        CHECK(shown.times == seen.times);
    }
}

TEST_CASE("The Pale Crawler bites, bites, then hunkers")
{
    Catalog catalog = starterCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10), {"pale_crawler"}));

    CHECK(fight.seenIntention(0).kind == MoveKind::Attack);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 44);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 38);

    Intention seen = fight.seenIntention(0);
    CHECK(seen.kind == MoveKind::Guard);
    CHECK(seen.amount == 8);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 38);
    CHECK(fight.state().enemies[0].guard == 8);

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 32);
    CHECK(fight.state().enemies[0].guard == 0);
}

TEST_CASE("Guard takes damage before health")
{
    Catalog catalog = starterCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10), {"pale_crawler"}));

    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 48);
    const Event* hit = lastEvent(fight, EventKind::Damaged);
    REQUIRE(hit != nullptr);
    CHECK(hit->who == HERO);
    CHECK(hit->amount == 2);
    CHECK(hit->guarded == 4);
}

TEST_CASE("An enemy's Guard lasts until the start of its next turn")
{
    Catalog catalog = starterCatalog();
    std::vector<std::string> deck = copies("brace", 15);
    for (const std::string& id : copies("pick_swing", 5))
    {
        deck.push_back(id);
    }
    Fight fight(catalog, setupWith(deck, {"pale_crawler"}));
    for (int i = 0; i < 3; ++i)
    {
        REQUIRE(fight.apply(Choice::endTurn()));
    }
    REQUIRE(fight.state().enemies[0].guard == 8);

    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].guard == 3);
    CHECK(fight.state().enemies[0].health == 24);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].guard == 0);
    CHECK(fight.state().enemies[0].health == 22);
}

TEST_CASE("The fight is lost when the hero's health reaches 0")
{
    Catalog catalog = starterCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"pale_crawler"});
    setup.health = 6;
    Fight fight(catalog, setup);

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 0);
    CHECK(fight.state().over);
    CHECK_FALSE(fight.state().won);
    CHECK(lastEvent(fight, EventKind::FightLost) != nullptr);
    CHECK_FALSE(fight.canApply(Choice::endTurn()));
}

TEST_CASE("Only the choices that were allowed are kept")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 5)));

    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK_FALSE(fight.apply(Choice::play(0)));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.choices() ==
          std::vector<Choice>{Choice::play(0, 0), Choice::endTurn()});
}

// Records

TEST_CASE("A record is written as text, and read back the same")
{
    Record record{RULES_VERSION, 42,
                  {Choice::play(0, 0), Choice::play(2), Choice::endTurn()}};
    std::string text = toText(record);
    CHECK(text == "record " + std::to_string(RULES_VERSION) +
                      " seed 42\nplay 0 0\nplay 2\nend\n");

    Record back;
    REQUIRE(fromText(text, back));
    CHECK(back.version == record.version);
    CHECK(back.seed == record.seed);
    CHECK(back.choices == record.choices);
}

TEST_CASE("fromText() reads Windows line endings too")
{
    Record record;
    REQUIRE(fromText("record 1 seed 42\r\nplay 1 0\r\nend\r\n", record));
    CHECK(record.choices ==
          std::vector<Choice>{Choice::play(1, 0), Choice::endTurn()});
}

TEST_CASE("fromText() refuses what isn't a record, and leaves it alone")
{
    Record record;
    record.seed = 7;
    CHECK_FALSE(fromText("hello", record));
    CHECK_FALSE(fromText("record 1 seed 42\nfly 3\n", record));
    CHECK_FALSE(fromText("record 1 seed 42\nplay x\n", record));
    CHECK(record.seed == 7);
}

TEST_CASE("Replaying a fight's choices plays the same fight")
{
    Catalog catalog = starterCatalog();
    Fight original(catalog, firstFight());
    playSimply(original);
    Record record{RULES_VERSION, original.seed(), original.choices()};

    Fight again(catalog, firstFight());
    REQUIRE(replay(again, record));
    CHECK(again.describe() == original.describe());
    CHECK(again.hash() == original.hash());
}

TEST_CASE("replay() refuses a record from another version or seed")
{
    Catalog catalog = starterCatalog();
    Fight fight(catalog, firstFight());
    CHECK_FALSE(replay(fight, Record{RULES_VERSION + 1, 42, {}}));
    CHECK_FALSE(replay(fight, Record{RULES_VERSION, 43, {}}));
}

// The first time it runs, this test plays the first fight and saves its
// record and final hash in the records folder. Every time after, it
// replays the saved record and checks that the fight ends the same way.
// Commit both files
TEST_CASE("The golden record still plays out the same")
{
    std::string folder = RECORDS_DIR;
    std::string recordPath = folder + "/first_fight.txt";
    std::string hashPath = folder + "/first_fight.hash";
    Catalog catalog = starterCatalog();

    std::ifstream recordFile(recordPath);
    if (!recordFile)
    {
        Fight fight(catalog, firstFight());
        playSimply(fight);
        Record record{RULES_VERSION, fight.seed(), fight.choices()};
        std::ofstream(recordPath) << toText(record);
        std::ofstream(hashPath) << fight.hash() << "\n";
        MESSAGE("Made the golden record. Commit both files in records");
        return;
    }

    std::stringstream text;
    text << recordFile.rdbuf();
    Record record;
    REQUIRE(fromText(text.str(), record));
    std::uint64_t expected = 0;
    std::ifstream(hashPath) >> expected;

    Fight fight(catalog, firstFight());
    REQUIRE(replay(fight, record));
    CHECK(fight.hash() == expected);
}
