#include "TestHelpers.h"
#include <cstddef>   // std::size_t, for the size of a deck
#include <string>    // std::to_string, for the encounters' ids
#include <utility>   // std::pair, for the cards to offer
#include "content/Load.h"
#include "doctest/doctest.h"

using namespace rules;

// The data files, loaded once for all the tests
static const content::Content& loaded()
{
    static const content::Content data = content::loadFolder(DATA_DIR);
    return data;
}

// Stops the test that asked, listing every problem, if the data files
// have any
static void requireNoProblems()
{
    std::string list;
    for (const content::Problem& problem : loaded().problems)
    {
        list += problem.file + " " + problem.entry + ": " + problem.what +
                "\n";
    }
    REQUIRE_MESSAGE(loaded().problems.empty(), list);
}

Catalog starterCatalog()
{
    requireNoProblems();
    return loaded().catalog;
}

std::vector<std::string> starterDeck()
{
    requireNoProblems();
    return loaded().tuning.startingDeck;
}

Catalog testCatalog()
{
    Catalog catalog = starterCatalog();
    EnemyDef dummy;
    dummy.id = "dummy";
    dummy.name = "Dummy";
    dummy.health = 20;
    catalog.enemies[dummy.id] = dummy;
    return catalog;
}

std::vector<std::string> copies(const std::string& id, int count)
{
    return std::vector<std::string>(static_cast<std::size_t>(count), id);
}

FightSetup setupWith(const std::vector<std::string>& deck,
                     const std::vector<std::string>& enemies)
{
    FightSetup setup;
    setup.deck = deck;
    setup.enemies = enemies;
    setup.shuffleDeck = false;
    return setup;
}

FightSetup firstFight()
{
    FightSetup setup;
    setup.deck = starterDeck();
    setup.enemies = {"pale_crawler"};
    setup.seed = 42;
    return setup;
}

std::vector<std::string> idsOf(const std::vector<Card>& pile)
{
    std::vector<std::string> ids;
    for (const Card& card : pile)
    {
        ids.push_back(card.id);
    }
    return ids;
}

const Event* lastEvent(const Fight& fight, EventKind kind)
{
    const std::vector<Event>& events = fight.events();
    for (auto event = events.rbegin(); event != events.rend(); ++event)
    {
        if (event->kind == kind)
        {
            return &*event;
        }
    }
    return nullptr;
}

// The place of the first living enemy, or NO_TARGET if there isn't one
static int firstLivingEnemy(const Fight& fight)
{
    const std::vector<Enemy>& enemies = fight.state().enemies;
    for (int i = 0; i < static_cast<int>(enemies.size()); ++i)
    {
        if (enemies[i].health > 0)
        {
            return i;
        }
    }
    return NO_TARGET;
}

RunTuning runTuning()
{
    RunTuning tuning;
    tuning.startingDeck = starterDeck();
    return tuning;
}

// A move that hits the hero this hard
static MoveDef biteOf(int amount)
{
    return {.id = "bite", .name = "Bite", .kind = MoveKind::Attack,
            .effects = {{.kind = EffectKind::Damage, .amount = amount,
                         .target = Target::Hero}}};
}

// An outcome of this kind, with this amount and id
static Outcome outcome(OutcomeKind kind, int amount = 0,
                       const std::string& id = "")
{
    return Outcome{kind, amount, id};
}

Catalog runCatalog()
{
    Catalog catalog = testCatalog();
    catalog.enemies["rat"] = {.id = "rat", .name = "Rat", .health = 1,
                              .moves = {biteOf(1)}, .pattern = {"bite"}};
    catalog.enemies["biter"] = {.id = "biter", .name = "Biter",
                                .health = 30, .moves = {biteOf(3)},
                                .pattern = {"bite"}};

    catalog.encounters.clear();
    int number = 0;
    for (Zone zone : {Zone::Upper, Zone::Middle, Zone::Deep})
    {
        for (PlaceKind kind : {PlaceKind::Fight, PlaceKind::HardFight})
        {
            std::string id = "rats_" + std::to_string(++number);
            catalog.encounters[id] = {id, zone, kind, {"rat"}};
        }
    }
    catalog.encounters["boss"] = {"boss", Zone::Deep, PlaceKind::Boss,
                                  {"rat"}};

    const std::pair<const char*, Rarity> offered[] = {
        {"jab", Rarity::Common},         {"kick", Rarity::Common},
        {"hook", Rarity::Uncommon},      {"elbow", Rarity::Uncommon},
        {"haymaker", Rarity::Rare},      {"uppercut", Rarity::Rare}};
    for (const auto& [id, rarity] : offered)
    {
        catalog.cards[id] = {.id = id, .name = id, .kind = CardKind::Attack,
                             .rarity = rarity, .cost = 1,
                             .effects = {{.kind = EffectKind::Damage,
                                          .amount = 3}}};
    }
    catalog.cards["brace_mended"] = {
        .id = "brace_mended", .name = "Brace+", .kind = CardKind::Skill,
        .rarity = Rarity::Mended, .cost = 1,
        .effects = {{.kind = EffectKind::Guard, .amount = 6,
                     .target = Target::Self}}};
    catalog.cards["brace"].mended = "brace_mended";

    catalog.finds["warm_stone"] = {
        .id = "warm_stone", .name = "Warm Stone",
        .triggers = {{.moment = Moment::PlaceEntered,
                      .effects = {{.kind = EffectKind::Heal, .amount = 2,
                                   .target = Target::Self}}}}};

    catalog.discoveries.clear();
    catalog.discoveries["fork"] = {
        "fork", "Fork", "Three ways on.",
        {{"Take the silver", {outcome(OutcomeKind::GainSilver, 30)}},
         {"Squeeze through",
          {outcome(OutcomeKind::LoseHealth, 6),
           outcome(OutcomeKind::AddCard, 0, "jab")}},
         {"Pay the guide",
          {outcome(OutcomeKind::PaySilver, 100),
           outcome(OutcomeKind::GainFind)}}}};
    catalog.discoveries["cut"] = {
        "cut", "Cut", "Sharp rocks.",
        {{"Climb", {outcome(OutcomeKind::LoseHealth, 20)}},
         {"Crawl", {outcome(OutcomeKind::LoseHealth, 20)}}}};
    catalog.discoveries["chooser"] = {
        "chooser", "Chooser", "A choice.",
        {{"Pick", {outcome(OutcomeKind::PickCard, 3)}},
         {"Leave one", {outcome(OutcomeKind::RemoveCard)}},
         {"Mend one", {outcome(OutcomeKind::MendCard)}}}};
    return catalog;
}

Map line(const std::vector<PlaceKind>& kinds)
{
    Map map;
    const int count = static_cast<int>(kinds.size());
    for (int place = 0; place < count; ++place)
    {
        map.places.push_back({kinds[static_cast<std::size_t>(place)],
                              place + 1, 2, {place + 1}});
    }
    map.places.push_back({PlaceKind::Boss, count + 1, 2, {}});
    return map;
}

void winFight(Run& run)
{
    for (int step = 0; step < 100 && run.state().phase == RunPhase::Fight;
         ++step)
    {
        const FightState& fight = run.fight()->state();
        int target = NO_TARGET;
        for (int i = 0; i < static_cast<int>(fight.enemies.size()); ++i)
        {
            if (target == NO_TARGET &&
                fight.enemies[static_cast<std::size_t>(i)].health > 0)
            {
                target = i;
            }
        }
        bool played = false;
        for (int i = 0; i < static_cast<int>(fight.hand.size()) && !played;
             ++i)
        {
            played = fight.hand[static_cast<std::size_t>(i)].id ==
                         "pick_swing" &&
                     run.apply(Choice::play(i, target));
        }
        if (!played)
        {
            run.apply(Choice::endTurn());
        }
    }
}

const Event* lastEvent(const Run& run, EventKind kind)
{
    const std::vector<Event>& events = run.events();
    for (auto event = events.rbegin(); event != events.rend(); ++event)
    {
        if (event->kind == kind)
        {
            return &*event;
        }
    }
    return nullptr;
}

void playSimply(Fight& fight)
{
    for (int step = 0; step < 200 && !fight.state().over; ++step)
    {
        int target = firstLivingEnemy(fight);
        int handSize = static_cast<int>(fight.state().hand.size());
        bool played = false;
        for (int card = 0; card < handSize && !played; ++card)
        {
            played = fight.apply(Choice::play(card, target)) ||
                     fight.apply(Choice::play(card));
        }
        if (!played)
        {
            fight.apply(Choice::endTurn());
        }
    }
}
