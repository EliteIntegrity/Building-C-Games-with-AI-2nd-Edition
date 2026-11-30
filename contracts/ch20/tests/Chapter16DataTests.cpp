// Chapter 16's tests of what the data files hold for a run: encounters,
// discoveries, mended cards and the run's tuning, and what the loader
// refuses
#include <string>    // std::string, for the data's text
#include <vector>    // std::vector, for an encounter's enemies
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "content/Load.h"

using namespace rules;

static const std::string CARDS = R"({ "cards": [
  { "id": "jab", "name": "Jab", "kind": "attack", "rarity": "common",
    "cost": 1, "text": "Deal 1 damage.",
    "effects": [ { "do": "damage", "amount": 1 } ] } ] })";

static const std::string ENEMIES = R"({ "enemies": [
  { "id": "rat", "name": "Rat", "health": 5,
    "moves": [ { "id": "nip", "name": "Nip", "kind": "attack",
                 "effects": [ { "do": "damage", "amount": 1 } ] } ],
    "pattern": [ "nip" ] } ] })";

static const std::string TUNING =
    R"({ "startingHealth": 30, "startingDeck": [ "jab" ] })";

static const std::string NO_FINDS = R"({ "finds": [] })";

// Loads these encounters, with the jab, the rat and the tuning above
static content::Content withEncounters(const std::string& list)
{
    return content::loadText(CARDS, ENEMIES, TUNING, NO_FINDS,
                             R"({ "encounters": [ )" + list + " ] }");
}

// Loads this discovery, with the jab, the rat and the tuning above
static content::Content withDiscovery(const std::string& discovery)
{
    return content::loadText(CARDS, ENEMIES, TUNING, NO_FINDS,
                             R"({ "encounters": [] })",
                             R"({ "discoveries": [ )" + discovery + " ] }");
}

// A discovery with these options
static std::string discovery(const std::string& options)
{
    return R"({ "id": "pool", "name": "Still Water", "text": "A pool.",
                "options": [ )" + options + " ] }";
}

TEST_CASE("The data can make a run, and every starting card can be mended")
{
    content::Content loaded = content::loadFolder(DATA_DIR);
    REQUIRE(loaded.problems.empty());
    CHECK(checkRun(loaded.catalog, loaded.tuning).empty());
    for (const std::string& id : loaded.tuning.startingDeck)
    {
        CAPTURE(id);
        const CardDef* card = loaded.catalog.findCard(id);
        REQUIRE(card != nullptr);
        const CardDef* mended = loaded.catalog.findCard(card->mended);
        REQUIRE(mended != nullptr);
        CHECK(mended->rarity == Rarity::Mended);
    }
}

TEST_CASE("Encounters load, with their zone, kind and enemies")
{
    content::Content loaded = withEncounters(R"(
      { "id": "pair", "zone": "middle", "kind": "hard_fight",
        "enemies": [ "rat", "rat" ] })");
    REQUIRE(loaded.problems.empty());
    const EncounterDef* pair = loaded.catalog.findEncounter("pair");
    REQUIRE(pair != nullptr);
    CHECK(pair->zone == Zone::Middle);
    CHECK(pair->kind == PlaceKind::HardFight);
    CHECK(pair->enemies == std::vector<std::string>{"rat", "rat"});
}

TEST_CASE("An encounter needs a zone, a kind and the data's enemies")
{
    for (const char* bad :
         {R"({ "id": "a", "zone": "attic", "kind": "fight",
               "enemies": [ "rat" ] })",
          R"({ "id": "a", "zone": "deep", "kind": "picnic",
               "enemies": [ "rat" ] })",
          R"({ "id": "a", "zone": "deep", "kind": "boss",
               "enemies": [] })",
          R"({ "id": "a", "zone": "deep", "kind": "boss",
               "enemies": [ "ghost" ] })",
          R"({ "id": "a", "zone": "deep", "kind": "fight",
               "enemies": [ "rat", "rat", "rat", "rat", "rat", "rat" ] })"})
    {
        CAPTURE(bad);
        CHECK_FALSE(withEncounters(bad).problems.empty());
    }
}

TEST_CASE("Discoveries load, with their options and outcomes")
{
    content::Content loaded = withDiscovery(discovery(R"(
      { "text": "Drink", "outcomes": [ { "do": "heal", "amount": 8 } ] },
      { "text": "Look closer", "outcomes": [
          { "do": "lose_health", "amount": 3 },
          { "do": "mend_card" } ] })"));
    REQUIRE(loaded.problems.empty());
    const DiscoveryDef* pool = loaded.catalog.findDiscovery("pool");
    REQUIRE(pool != nullptr);
    CHECK(pool->name == "Still Water");
    REQUIRE(pool->options.size() == 2);
    REQUIRE(pool->options[0].outcomes.size() == 1);
    CHECK(pool->options[0].outcomes[0].kind == OutcomeKind::Heal);
    CHECK(pool->options[0].outcomes[0].amount == 8);
    REQUIRE(pool->options[1].outcomes.size() == 2);
    CHECK(pool->options[1].outcomes[1].kind == OutcomeKind::MendCard);
}

TEST_CASE("A discovery needs two or three options that the format knows")
{
    const std::string drink =
        R"({ "text": "Drink", "outcomes": [ { "do": "heal", "amount": 8 } ] })";
    for (const std::string& options :
         {drink,
          drink + "," + drink + "," + drink + "," + drink,
          drink + R"(, { "text": "Fly", "outcomes": [ { "do": "fly" } ] })",
          drink + R"(, { "text": "Take", "outcomes": [
              { "do": "add_card", "card": "no_such_card" } ] })",
          drink + R"(, { "text": "Find", "outcomes": [
              { "do": "gain_find", "find": "no_such_find" } ] })",
          drink + R"(, { "text": "Both", "outcomes": [
              { "do": "pick_card", "amount": 3 },
              { "do": "heal", "amount": 2 } ] })",
          drink + R"(, { "text": "Heal", "outcomes": [ { "do": "heal" } ] })",
          drink + R"(, { "text": "Many", "outcomes": [
              { "do": "pick_card", "amount": 6 } ] })"})
    {
        CAPTURE(options);
        CHECK_FALSE(withDiscovery(discovery(options)).problems.empty());
    }
}

TEST_CASE("A card's mended form must be another card, of rarity mended")
{
    auto loadMended = [](const std::string& mendedRarity,
                         const std::string& mended)
    {
        return content::loadText(R"({ "cards": [
          { "id": "jab", "name": "Jab", "kind": "attack", "rarity": "common",
            "cost": 1, "text": "Deal 1 damage.", "mended": ")" + mended +
                                     R"(",
            "effects": [ { "do": "damage", "amount": 1 } ] },
          { "id": "jab_mended", "name": "Jab+", "kind": "attack",
            "rarity": ")" + mendedRarity + R"(", "cost": 0,
            "text": "Deal 2 damage.",
            "effects": [ { "do": "damage", "amount": 2 } ] } ] })",
                                 ENEMIES, TUNING);
    };
    content::Content good = loadMended("mended", "jab_mended");
    REQUIRE(good.problems.empty());
    CHECK(good.catalog.findCard("jab")->mended == "jab_mended");
    CHECK(good.catalog.findCard("jab_mended")->rarity == Rarity::Mended);
    CHECK_FALSE(loadMended("common", "jab_mended").problems.empty());
    CHECK_FALSE(loadMended("mended", "no_such_card").problems.empty());
}

TEST_CASE("The run's tuning loads, and what it leaves out keeps the design's")
{
    content::Content loaded = content::loadText(
        CARDS, ENEMIES,
        R"({ "startingHealth": 30, "startingDeck": [ "jab" ],
             "restHeal": 20, "placeWeights": { "fight": 50 } })");
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.tuning.startingHealth == 30);
    CHECK(loaded.tuning.restHeal == 20);
    CHECK(loaded.tuning.rareOdds == 3);
    CHECK(loaded.tuning.startingLamp == 6);
    CHECK(loaded.tuning.places.fight == 50);
    CHECK(loaded.tuning.places.camp == 13);
}

TEST_CASE("The run's tuning refuses odds that aren't out of 100, and more")
{
    for (const char* extra :
         {R"("commonOdds": 50)", R"("fightSilverLeast": 30)",
          R"("startingLamp": 11)", R"("rewardCards": 0)",
          R"("removePrice": -1)", R"("placeWeights": { "fight": -1 })",
          R"("placeWeights": { "elite": 5 })"})
    {
        CAPTURE(extra);
        content::Content loaded = content::loadText(
            CARDS, ENEMIES,
            std::string(R"({ "startingHealth": 30, "startingDeck": [ "jab" ],
                             )") + extra + " }");
        CHECK_FALSE(loaded.problems.empty());
    }
}
