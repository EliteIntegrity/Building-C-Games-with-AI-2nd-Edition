// Chapter 16's tests of what the data files hold for a run: encounters,
// discoveries, mended cards and the run's tuning, and what the loader
// refuses
#include <optional>  // std::nullopt, for a file left out
#include <string>    // std::string, for the data's text
#include <vector>    // std::vector, for an encounter's enemies
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "content/Load.h"

using namespace rules;

// The JSON below is in our format, which says the same things as the book's
// in other words. Our files are each a list, but tuning.json, an object,
// where the book's are each an object that holds one. Ours writes out the
// target of each damage, where the book's may leave it out. Our tuning
// names the place weights places, the lamp's starting level lamp and the
// price of leaving a card behind leavePrice, for the book's placeWeights,
// startingLamp and removePrice, and keeps the run's numbers in the content's
// Tuning's run. Ours calls the flooded middle flooded, for the book's
// middle. Ours checks an option's text against its outcomes' amounts, as a
// card's is checked, so each option's text here says its numbers, so that
// each is refused, or not, for what the check is about. Our loader
// refuses an encounters.json that lacks any zone's fight or hard fight or a
// boss, which the book's leaves to its checkRun(), so withEncounters() puts
// a fight and a hard fight of the rat's in each zone, and a boss, after the
// test's own, for the same reason. And ours leaves a file out with
// std::nullopt, where the book's hands an empty list

static const std::string CARDS = R"([
  { "id": "jab", "name": "Jab", "kind": "attack", "rarity": "common",
    "cost": 1, "text": "Deal 1 damage.",
    "effects": [ { "do": "damage", "amount": 1,
                   "target": "chosen" } ] } ])";

static const std::string ENEMIES = R"([
  { "id": "rat", "name": "Rat", "health": 5,
    "moves": [ { "id": "nip", "name": "Nip", "kind": "attack",
                 "effects": [ { "do": "damage", "amount": 1,
                                "target": "hero" } ] } ],
    "pattern": [ "nip" ] } ])";

static const std::string TUNING =
    R"({ "startingHealth": 30, "startingDeck": [ "jab" ] })";

static const std::string NO_FINDS = R"([])";

// A fight and a hard fight of the rat's in each zone, and a boss, which
// our encounters.json needs, after the test's own
static const std::string EVERY_ZONE = R"(,
  { "id": "upper_fight", "zone": "upper", "kind": "fight",
    "enemies": [ "rat" ] },
  { "id": "upper_hard", "zone": "upper", "kind": "hard_fight",
    "enemies": [ "rat" ] },
  { "id": "flooded_fight", "zone": "flooded", "kind": "fight",
    "enemies": [ "rat" ] },
  { "id": "flooded_hard", "zone": "flooded", "kind": "hard_fight",
    "enemies": [ "rat" ] },
  { "id": "deep_fight", "zone": "deep", "kind": "fight",
    "enemies": [ "rat" ] },
  { "id": "deep_hard", "zone": "deep", "kind": "hard_fight",
    "enemies": [ "rat" ] },
  { "id": "the_boss", "zone": "deep", "kind": "boss",
    "enemies": [ "rat" ] })";

// Loads these encounters, with the jab, the rat and the tuning above
static content::Content withEncounters(const std::string& list)
{
    return content::loadText(CARDS, ENEMIES, TUNING, NO_FINDS,
                             "[ " + list + EVERY_ZONE + " ]");
}

// Loads this discovery, with the jab, the rat and the tuning above
static content::Content withDiscovery(const std::string& discovery)
{
    return content::loadText(CARDS, ENEMIES, TUNING, NO_FINDS, std::nullopt,
                             "[ " + discovery + " ]");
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
    // Our checkRunSetup() checks a run's setup, the game's own from the
    // data here, from seed 1, for the book's checkRun() of the catalog and
    // the tuning
    CHECK(checkRunSetup(loaded.catalog,
                        newRun(loaded.catalog, loaded.tuning.run,
                               loaded.tuning.startingDeck,
                               loaded.tuning.startingHealth, 1,
                               loaded.fingerprint))
              .empty());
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
      { "id": "pair", "zone": "flooded", "kind": "hard_fight",
        "enemies": [ "rat", "rat" ] })");
    REQUIRE(loaded.problems.empty());
    const EncounterDef* pair = loaded.catalog.findEncounter("pair");
    REQUIRE(pair != nullptr);
    CHECK(pair->zone == Zone::Flooded);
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
      { "text": "Drink, and heal 8",
        "outcomes": [ { "do": "heal", "amount": 8 } ] },
      { "text": "Look closer, and lose 3 health", "outcomes": [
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

// A different rule, so this fails once, for "Both": the book's option may
// have only one outcome that lets the player choose, and only as its last,
// and our may have a pick_card anywhere, whose cards the hero chooses
// from once the rest are done
TEST_CASE("A discovery needs two or three options that the format knows" *
          doctest::expected_failures(1))
{
    const std::string drink = R"({ "text": "Drink, and heal 8",
        "outcomes": [ { "do": "heal", "amount": 8 } ] })";
    for (const std::string& options :
         {drink,
          drink + "," + drink + "," + drink + "," + drink,
          drink + R"(, { "text": "Fly", "outcomes": [ { "do": "fly" } ] })",
          drink + R"(, { "text": "Take", "outcomes": [
              { "do": "add_card", "card": "no_such_card" } ] })",
          drink + R"(, { "text": "Find", "outcomes": [
              { "do": "gain_find", "find": "no_such_find" } ] })",
          drink + R"(, { "text": "Both: pick of 3, and heal 2",
              "outcomes": [
              { "do": "pick_card", "amount": 3 },
              { "do": "heal", "amount": 2 } ] })",
          drink + R"(, { "text": "Heal", "outcomes": [ { "do": "heal" } ] })",
          drink + R"(, { "text": "Many: pick of 6", "outcomes": [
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
        return content::loadText(R"([
          { "id": "jab", "name": "Jab", "kind": "attack", "rarity": "common",
            "cost": 1, "text": "Deal 1 damage.", "mended": ")" + mended +
                                     R"(",
            "effects": [ { "do": "damage", "amount": 1,
                           "target": "chosen" } ] },
          { "id": "jab_mended", "name": "Jab+", "kind": "attack",
            "rarity": ")" + mendedRarity + R"(", "cost": 0,
            "text": "Deal 2 damage.",
            "effects": [ { "do": "damage", "amount": 2,
                           "target": "chosen" } ] } ])",
                                 ENEMIES, TUNING);
    };
    content::Content good = loadMended("mended", "jab_mended");
    REQUIRE(good.problems.empty());
    CHECK(good.catalog.findCard("jab")->mended == "jab_mended");
    CHECK(good.catalog.findCard("jab_mended")->rarity == Rarity::Mended);
    CHECK_FALSE(loadMended("common", "jab_mended").problems.empty());
    CHECK_FALSE(loadMended("mended", "no_such_card").problems.empty());
}

// Different numbers, so this fails twice, at the checks of the rare odds
// and the camp's weight: where tuning.json leaves them out, the book's
// rare odds are 3 in each hundred cards offered and its camp's weight 13,
// and our rare weight is 10, of 100 in all, and its camp's weight 12.
// Our rarities are weights, which say the same as the book's odds when
// they add up to 100, as both games' do
TEST_CASE("The run's tuning loads, and what it leaves out keeps the design's"
          * doctest::expected_failures(2))
{
    content::Content loaded = content::loadText(
        CARDS, ENEMIES,
        R"({ "startingHealth": 30, "startingDeck": [ "jab" ],
             "restHeal": 20, "places": { "fight": 50 } })");
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.tuning.startingHealth == 30);
    CHECK(loaded.tuning.run.restHeal == 20);
    CHECK(loaded.tuning.run.rarities.rare == 3);
    CHECK(loaded.tuning.run.lamp == 6);
    CHECK(loaded.tuning.run.places.fight == 50);
    CHECK(loaded.tuning.run.places.camp == 13);
}

// Two of the book's fields here, commonOdds and fightSilverLeast, have no
// field of ours: our rarities are weights, which needn't add up to 100,
// and ours pays a fight's silver as one number, fightSilver, not a range. So
// they're left in the book's words, which ours refuses as fields that
// tuning.json doesn't have, and not for the book's reasons
TEST_CASE("The run's tuning refuses odds that aren't out of 100, and more")
{
    for (const char* extra :
         {R"("commonOdds": 50)", R"("fightSilverLeast": 30)",
          R"("lamp": 11)", R"("rewardCards": 0)",
          R"("leavePrice": -1)", R"("places": { "fight": -1 })",
          R"("places": { "elite": 5 })"})
    {
        CAPTURE(extra);
        content::Content loaded = content::loadText(
            CARDS, ENEMIES,
            std::string(R"({ "startingHealth": 30, "startingDeck": [ "jab" ],
                             )") + extra + " }");
        CHECK_FALSE(loaded.problems.empty());
    }
}
