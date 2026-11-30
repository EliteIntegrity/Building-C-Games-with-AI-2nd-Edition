// Chapter 8's tests: the data files, and the loader that checks them
#include <algorithm>   // std::count_if, for counting events
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "content/Load.h"

using namespace rules;

// A small set of files that's valid, for the tests below to break one
// piece at a time
//
// Ours differ from the book's in two ways here. Our cards.json and
// enemies.json are each a list, where the book's are an object that holds
// one. And ours write out a damage effect's target, where the book's
// leaves it out, to mean the chosen enemy on a card and the hero on a move
static const std::string GOOD_CARDS = R"([
  { "id": "jab", "name": "Jab", "kind": "attack", "rarity": "common",
    "cost": 1, "text": "Deal 3 damage.",
    "effects": [ { "do": "damage", "amount": 3, "target": "chosen" } ] } ])";

static const std::string GOOD_ENEMIES = R"([
  { "id": "rat", "name": "Rat", "health": 5,
    "moves": [ { "id": "nip", "name": "Nip", "kind": "attack",
                 "effects": [ { "do": "damage", "amount": 1,
                                "target": "hero" } ] } ],
    "pattern": [ "nip" ] } ])";

static const std::string GOOD_TUNING =
    R"({ "startingHealth": 30, "startingDeck": [ "jab" ] })";

// Whether the loader reported a problem in this file, with this entry,
// whose message mentions these words
static bool hasProblem(const content::Content& loaded,
                       const std::string& file, const std::string& entry,
                       const std::string& words)
{
    for (const content::Problem& problem : loaded.problems)
    {
        if (problem.file == file && problem.entry == entry &&
            problem.what.find(words) != std::string::npos)
        {
            return true;
        }
    }
    return false;
}

// The real data files

TEST_CASE("The data files load without problems")
{
    content::Content loaded = content::loadFolder(DATA_DIR);
    CHECK(loaded.problems.empty());
    CHECK(loaded.tuning.startingHealth == 50);
    CHECK(loaded.catalog.findCard("pick_swing") != nullptr);
    CHECK(loaded.catalog.findEnemy("pale_crawler") != nullptr);
}

TEST_CASE("The Drip Bat is in the data, as designed")
{
    Catalog catalog = starterCatalog();
    const EnemyDef* bat = catalog.findEnemy("drip_bat");
    REQUIRE(bat != nullptr);
    CHECK(bat->name == "Drip Bat");
    CHECK(bat->health == 10);
    CHECK(bat->pattern == std::vector<std::string>{"swoop"});
    const MoveDef* swoop = bat->findMove("swoop");
    REQUIRE(swoop != nullptr);
    CHECK(swoop->kind == MoveKind::Attack);
    REQUIRE(swoop->effects.size() == 1);
    CHECK(swoop->effects[0].kind == EffectKind::Damage);
    CHECK(swoop->effects[0].amount == 3);
    CHECK(swoop->effects[0].target == Target::Hero);
}

TEST_CASE("Two Drip Bats fight at once")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog,
                setupWith(copies("brace", 10), {"drip_bat", "drip_bat"}));
    REQUIRE(fight.state().enemies.size() == 2);

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 44);
    const std::vector<Event>& events = fight.events();
    auto moved = std::count_if(events.begin(), events.end(),
                               [](const Event& event)
                               {
                                   return event.kind ==
                                          EventKind::EnemyMoved;
                               });
    CHECK(moved == 2);
}

// The loader's checks

TEST_CASE("A small valid set of files loads")
{
    content::Content loaded =
        content::loadText(GOOD_CARDS, GOOD_ENEMIES, GOOD_TUNING);
    CHECK(loaded.problems.empty());
    REQUIRE(loaded.catalog.findCard("jab") != nullptr);
    CHECK(loaded.catalog.findCard("jab")->cost == 1);
    CHECK(loaded.catalog.findEnemy("rat") != nullptr);
    CHECK(loaded.tuning.startingHealth == 30);
    CHECK(loaded.tuning.startingDeck == std::vector<std::string>{"jab"});
}

TEST_CASE("Broken JSON is refused, saying where it broke")
{
    // This is the start of the book's layout, but it's broken JSON in ours
    // too, so it's as the book has it
    content::Content loaded =
        content::loadText(R"({ "cards": [ )", GOOD_ENEMIES, GOOD_TUNING);
    CHECK(hasProblem(loaded, "cards.json", "", "line"));
}

TEST_CASE("An effect the format doesn't know is refused")
{
    std::string cards = GOOD_CARDS;
    cards.replace(cards.find("\"damage\""), 8, "\"punch\"");
    content::Content loaded =
        content::loadText(cards, GOOD_ENEMIES, GOOD_TUNING);
    CHECK(hasProblem(loaded, "cards.json", "jab", "punch"));
}

TEST_CASE("A misspelled field is refused")
{
    std::string cards = GOOD_CARDS;
    cards.replace(cards.find("\"cost\""), 6, "\"cots\"");
    content::Content loaded =
        content::loadText(cards, GOOD_ENEMIES, GOOD_TUNING);
    CHECK(hasProblem(loaded, "cards.json", "jab", "cots"));
}

TEST_CASE("A repeated id is refused")
{
    std::string card = GOOD_CARDS.substr(GOOD_CARDS.find('{', 1));
    card = card.substr(0, card.rfind(']'));
    std::string cards = R"([ )" + card + ", " + card + " ]";
    content::Content loaded =
        content::loadText(cards, GOOD_ENEMIES, GOOD_TUNING);
    // Ours names the id in the problem's entry, and says "an earlier card
    // has the same id", where the book's names it in what's wrong too
    CHECK(hasProblem(loaded, "cards.json", "jab", "the same id"));
}

TEST_CASE("A pattern that names a missing move is refused")
{
    std::string enemies = GOOD_ENEMIES;
    enemies.replace(enemies.rfind("\"nip\""), 5, "\"bite\"");
    content::Content loaded =
        content::loadText(GOOD_CARDS, enemies, GOOD_TUNING);
    CHECK(hasProblem(loaded, "enemies.json", "rat", "bite"));
}

TEST_CASE("A card's text must match the numbers in its effects")
{
    std::string cards = GOOD_CARDS;
    cards.replace(cards.find("Deal 3"), 6, "Deal 4");
    content::Content loaded =
        content::loadText(cards, GOOD_ENEMIES, GOOD_TUNING);
    CHECK(hasProblem(loaded, "cards.json", "jab", "4"));
}

TEST_CASE("The starting deck can only name cards that exist")
{
    content::Content loaded = content::loadText(
        GOOD_CARDS, GOOD_ENEMIES,
        R"({ "startingHealth": 30, "startingDeck": [ "jab", "kick" ] })");
    CHECK(hasProblem(loaded, "tuning.json", "", "kick"));
}

TEST_CASE("Every problem is reported, not just the first")
{
    std::string cards = GOOD_CARDS;
    cards.replace(cards.find("\"cost\""), 6, "\"cots\"");
    std::string enemies = GOOD_ENEMIES;
    enemies.replace(enemies.rfind("\"nip\""), 5, "\"bite\"");
    content::Content loaded =
        content::loadText(cards, enemies, GOOD_TUNING);
    CHECK(hasProblem(loaded, "cards.json", "jab", "cots"));
    CHECK(hasProblem(loaded, "enemies.json", "rat", "bite"));
}

TEST_CASE("The fingerprint follows the content, not the spacing")
{
    content::Content first =
        content::loadText(GOOD_CARDS, GOOD_ENEMIES, GOOD_TUNING);
    content::Content again =
        content::loadText(GOOD_CARDS + "\n\n", GOOD_ENEMIES, GOOD_TUNING);
    CHECK(first.fingerprint == again.fingerprint);

    std::string cards = GOOD_CARDS;
    cards.replace(cards.find("Deal 3"), 6, "Deal 4");
    cards.replace(cards.find("\"amount\": 3"), 11, "\"amount\": 4");
    content::Content retuned =
        content::loadText(cards, GOOD_ENEMIES, GOOD_TUNING);
    CHECK(retuned.problems.empty());
    CHECK(retuned.fingerprint != first.fingerprint);
}
