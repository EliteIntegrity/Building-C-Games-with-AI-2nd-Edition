// Chapter 8's tests of the real data in data/: it loads with no problems,
// holds the design's starting deck, cards and enemies, lets two Drip Bats
// fight at once, and replays the golden record to its hash with every card
// loaded from JSON. The rules the data must keep are tested with bad data,
// in Chapter08FileTests.cpp, Chapter08CardTests.cpp,
// Chapter08EffectTests.cpp and Chapter08EnemyTests.cpp, and the fingerprint
// in Chapter08FingerprintTests.cpp
#include <optional>  // std::optional, for the golden record
#include <string>    // std::string and std::stoull, for ids and the hash
#include <vector>    // std::vector, for decks, events and problems
#include "content/Load.h"
#include "doctest/doctest.h"
#include "Chapter16DataHelpers.h"
#include "TestHelpers.h"

using namespace rules;

// The kinds of these events, up to the first of this kind
static std::vector<EventKind> kindsBefore(const std::vector<Event>& events,
                                          EventKind kind)
{
    return kindsOf(splitAt(events, kind).first);
}

TEST_CASE("The real data folder loads with no problems")
{
    const content::Content data = content::loadFolder(DATA_DIR);
    CHECK(data.problems == std::vector<content::Problem>{});
    CHECK(data.fingerprint != 0);
    CHECK(data.catalog.findCard("pick_swing") != nullptr);
    CHECK(data.catalog.findEnemy("drip_bat") != nullptr);

    // Its files' text loads to the same, as it would on any computer. There
    // are four since Chapter 11 brought finds.json, and six since Chapter 16
    // brought encounters.json and discoveries.json
    const content::Content text =
        content::loadText(dataText("cards.json"), dataText("enemies.json"),
                          dataText("tuning.json"), dataText("finds.json"),
                          realText("encounters.json"),
                          realText("discoveries.json"));
    CHECK(text.problems.empty());
    CHECK(text.fingerprint == data.fingerprint);
    CHECK(text.tuning == data.tuning);
}

TEST_CASE("The tuning is the design's: 50 health and the starting deck")
{
    const content::Content& data = realData();
    REQUIRE(data.problems.empty());
    CHECK(data.tuning.startingHealth == 50);
    CHECK(data.tuning.startingDeck ==
          std::vector<std::string>{"pick_swing", "pick_swing", "pick_swing",
                                   "pick_swing", "brace", "brace", "brace",
                                   "brace", "trim_the_wick",
                                   "trim_the_wick"});

    // The earlier chapters' tests have them from these helpers, which stand
    // in for the rules' own
    CHECK(starterDeck() == data.tuning.startingDeck);
    CHECK(firstFight().deck == data.tuning.startingDeck);
    CHECK(firstFight().health == data.tuning.startingHealth);
}

TEST_CASE("Pick Swing, Brace and Trim the Wick are the design's")
{
    const Catalog catalog = starterCatalog();

    const CardDef* swing = catalog.findCard("pick_swing");
    REQUIRE(swing != nullptr);
    CHECK(swing->id == "pick_swing");
    CHECK(swing->name == "Pick Swing");
    CHECK(swing->kind == CardKind::Attack);
    CHECK(swing->rarity == Rarity::Starter);
    CHECK(swing->cost == 1);
    CHECK(swing->text == "Deal 5 damage");
    CHECK(effectsText(swing->effects) == "damage 5 x1 at chosen");
    CHECK(needsTarget(*swing));

    const CardDef* brace = catalog.findCard("brace");
    REQUIRE(brace != nullptr);
    CHECK(brace->id == "brace");
    CHECK(brace->name == "Brace");
    CHECK(brace->kind == CardKind::Skill);
    CHECK(brace->rarity == Rarity::Starter);
    CHECK(brace->cost == 1);
    CHECK(brace->text == "Gain 4 Guard");
    CHECK(effectsText(brace->effects) == "guard 4 x1 at self");
    CHECK_FALSE(needsTarget(*brace));

    // Its effects aren't aimed at anyone, so the data gives them no target,
    // and the loader aims them at self. So it needs no enemy to play
    const CardDef* trim = catalog.findCard("trim_the_wick");
    REQUIRE(trim != nullptr);
    CHECK(trim->id == "trim_the_wick");
    CHECK(trim->name == "Trim the Wick");
    CHECK(trim->kind == CardKind::Skill);
    CHECK(trim->rarity == Rarity::Starter);
    CHECK(trim->cost == 0);
    CHECK(trim->text == "Gain 1 Light, then draw a card");
    CHECK(effectsText(trim->effects) ==
          "change_light 1 x1 at self; draw 1 x1 at self");
    CHECK_FALSE(needsTarget(*trim));
}

TEST_CASE("The Pale Crawler and the Drip Bat are the design's")
{
    const Catalog catalog = starterCatalog();

    // Bite comes first in its moves and Hunker second, as EnemyMoved
    // counts them
    const EnemyDef* crawler = catalog.findEnemy("pale_crawler");
    REQUIRE(crawler != nullptr);
    CHECK(crawler->id == "pale_crawler");
    CHECK(crawler->name == "Pale Crawler");
    CHECK(crawler->health == 24);
    REQUIRE(crawler->moves.size() == 2);
    CHECK(crawler->moves[0].id == "bite");
    CHECK(crawler->moves[0].name == "Bite");
    CHECK(crawler->moves[0].kind == MoveKind::Attack);
    CHECK(effectsText(crawler->moves[0].effects) == "damage 6 x1 at hero");
    CHECK(crawler->moves[1].id == "hunker");
    CHECK(crawler->moves[1].name == "Hunker");
    CHECK(crawler->moves[1].kind == MoveKind::Guard);
    CHECK(effectsText(crawler->moves[1].effects) == "guard 8 x1 at self");
    CHECK(crawler->pattern ==
          std::vector<std::string>{"bite", "bite", "hunker"});

    const EnemyDef* bat = catalog.findEnemy("drip_bat");
    REQUIRE(bat != nullptr);
    CHECK(bat->id == "drip_bat");
    CHECK(bat->name == "Drip Bat");
    CHECK(bat->health == 10);
    REQUIRE(bat->moves.size() == 1);
    CHECK(bat->moves[0].id == "swoop");
    CHECK(bat->moves[0].name == "Swoop");
    CHECK(bat->moves[0].kind == MoveKind::Attack);
    CHECK(effectsText(bat->moves[0].effects) == "damage 3 x1 at hero");
    CHECK(bat->pattern == std::vector<std::string>{"swoop"});
}

TEST_CASE("Two Drip Bats fight at once, each with its own health")
{
    // The mixed deck, unshuffled, against two Drip Bats
    const Catalog catalog = starterCatalog();
    const FightSetup setup = setupWith(mixedDeck(), {"drip_bat", "drip_bat"});
    REQUIRE(checkSetup(catalog, setup).empty());
    Fight fight(catalog, setup);

    // In the Bright, each shows its Swoop: an attack of 3
    const FightView start = fight.view();
    REQUIRE(start.enemies.size() == 2);
    for (const EnemyView& bat : start.enemies)
    {
        CHECK(bat.id == "drip_bat");
        CHECK(bat.health == 10);
        CHECK(bat.maxHealth == 10);
        CHECK(bat.intention == Intention{.kind = MoveKind::Attack,
                                         .amount = 3,
                                         .move = "swoop"});
    }

    // A Pick Swing at the second hurts only the second
    REQUIRE(fight.apply(Choice::play(0, 1)));
    CHECK(fight.state().enemies[0].health == 10);
    CHECK(fight.state().enemies[1].health == 5);

    // In the enemies' turn, each swoops, from left to right
    const std::vector<Event> first =
        splitAt(choose(fight, Choice::endTurn()), EventKind::EnemyMoved)
            .second;
    REQUIRE(kindsBefore(first, EventKind::TurnStarted) ==
            std::vector<EventKind>{EventKind::EnemyMoved, EventKind::Damaged,
                                   EventKind::EnemyMoved,
                                   EventKind::Damaged});
    CHECK(first[0].who == 0);
    CHECK(first[0].amount == 0);   // Swoop, the first of its moves
    CHECK(first[1].who == HERO);
    CHECK(first[1].amount == 3);
    CHECK(first[2].who == 1);
    CHECK(first[2].amount == 0);
    CHECK(first[3].who == HERO);
    CHECK(first[3].amount == 3);
    CHECK(fight.state().health == 44);

    // A second Pick Swing kills the second, and the fight goes on. The dead
    // one keeps its place, shows nothing, and can't be played at. The
    // first's frenzy, from Chapter 11, gives it 2 Might, so its Swoop now
    // shows 5, and from Chapter 14, its parts: the Swoop's 3 and the 2 Might
    REQUIRE(idsOf(fight.state().hand) ==
            std::vector<std::string>{"brace", "brace", "pick_swing",
                                     "pick_swing", "brace"});
    REQUIRE(fight.apply(Choice::play(2, 1)));
    const Event* died = lastEvent(fight, EventKind::Died);
    REQUIRE(died != nullptr);
    CHECK(died->who == 1);
    CHECK_FALSE(fight.state().over);
    CHECK(fight.state().enemies[0].statuses.might == 2);
    const FightView view = fight.view();
    CHECK(view.enemies[1].health == 0);
    CHECK(view.enemies[1].intention == Intention{});
    CHECK(view.enemies[0].intention ==
          Intention{.kind = MoveKind::Attack,
                    .amount = 5,
                    .parts = {basePart(3), statusPart(Status::Might, 2)},
                    .move = "swoop"});
    CHECK(refuses(fight, Choice::play(2, 1)));

    // A Brace, and a Pick Swing at the first. Then only the first swoops,
    // for 5, into the Guard
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(1, 0)));
    CHECK(fight.state().enemies[0].health == 5);
    const std::vector<Event> second =
        splitAt(choose(fight, Choice::endTurn()), EventKind::EnemyMoved)
            .second;
    REQUIRE(kindsBefore(second, EventKind::TurnStarted) ==
            std::vector<EventKind>{EventKind::EnemyMoved,
                                   EventKind::Damaged});
    CHECK(second[0].who == 0);
    CHECK(second[1].who == HERO);
    CHECK(second[1].amount == 1);
    CHECK(second[1].blocked == 4);
    CHECK(fight.state().health == 43);

    // A third Pick Swing kills the first too, and wins the fight
    REQUIRE(fight.state().hand.at(0) == Card{"pick_swing", 10});
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().over);
    CHECK(fight.state().won);
    std::vector<int> deaths;
    for (const Event& event : fight.events())
    {
        if (event.kind == EventKind::Died)
        {
            deaths.push_back(event.who);
        }
    }
    CHECK(deaths == std::vector<int>{1, 0});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The golden record replays to its hash, with its cards from JSON")
{
    const content::Content data = content::loadFolder(DATA_DIR);
    REQUIRE(data.problems.empty());

    // The first fight, made from the tuning: its health and starting deck
    FightSetup setup;
    setup.enemies = {"pale_crawler"};
    setup.deck = data.tuning.startingDeck;
    setup.health = data.tuning.startingHealth;
    setup.maxHealth = data.tuning.startingHealth;
    setup.light = 6;
    setup.seed = FIRST_FIGHT_SEED;
    REQUIRE(checkSetup(data.catalog, setup).empty());

    const std::string records = RECORDS_DIR;
    const std::optional<Record> golden =
        Record::fromText(readText(records + "/first_fight.txt"));
    REQUIRE(golden.has_value());
    Fight fight(data.catalog, setup);
    REQUIRE(replay(fight, *golden));
    CHECK(fight.state().won);

    // The hash is saved as 16 hexadecimal digits
    const std::string saved = readText(records + "/first_fight.hash");
    REQUIRE(saved.size() >= 16);
    CHECK(fight.hash() == std::stoull(saved.substr(0, 16), nullptr, 16));
}
