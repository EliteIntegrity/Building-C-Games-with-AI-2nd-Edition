// The helpers the book's tests need that ours lack, as TestHelpers.h
// says.
#include "TestHelpers.h"
#include <cstddef>   // std::size_t, for places in lists
#include <string>    // std::to_string, for the encounters' ids
#include <utility>   // std::pair, for the cards to offer
#include "screen/run/EndScreens.h"

using namespace rules;

FightSetup setupWith(const std::vector<std::string>& deck)
{
    return setupWith(deck, {"dummy"});
}

FightSetup firstFight(std::uint32_t seed)
{
    FightSetup setup = firstFight();
    setup.seed = seed;
    return setup;
}

const ChanceDef* findChance(const EnemyDef& enemy, const std::string& id)
{
    for (const ChanceDef& chance : enemy.chances)
    {
        if (chance.id == id)
        {
            return &chance;
        }
    }
    return nullptr;
}

std::string hexHash(std::uint64_t hash)
{
    const char* digits = "0123456789abcdef";
    std::string text(16, '0');
    for (auto place = text.rbegin(); place != text.rend(); ++place)
    {
        *place = digits[hash % 16];
        hash /= 16;
    }
    return text;
}

RunTuning runTuning()
{
    RunTuning tuning;
    tuning.startingSilver = 0;
    tuning.commonPrice = 50;
    tuning.uncommonPrice = 75;
    tuning.rarePrice = 150;
    tuning.findPrice = 150;
    tuning.leavePrice = 75;
    tuning.rarities = {.common = 60, .uncommon = 37, .rare = 3};
    tuning.places = {.fight = 45, .hardFight = 12, .discovery = 22,
                     .trader = 8, .camp = 13};
    return tuning;
}

RunSetup runSetup(const Catalog& catalog, std::uint32_t seed)
{
    return newRun(catalog, runTuning(), starterDeck(), 50, seed, 0);
}

RunSetup setupOn(const Map& map, std::uint32_t seed)
{
    RunSetup setup;
    setup.seed = seed;
    setup.tuning = runTuning();
    setup.map = map;
    setup.deck = starterDeck();
    setup.health = 50;
    setup.maxHealth = 50;
    setup.lamp = setup.tuning.lamp;
    setup.silver = setup.tuning.startingSilver;

    // A line's own places are in LINE_COLUMN, under its camps in the column
    // beside it, so the hero starts at the last camp, just above them
    for (const Place& place : map.places)
    {
        if (place.column == LINE_COLUMN)
        {
            setup.level = place.level - 1;
            setup.column = setup.level > 0 ? LINE_COLUMN - 1 : 0;
            break;
        }
    }
    return setup;
}

std::string ratEncounter(PlaceKind kind, int level)
{
    if (kind == PlaceKind::Boss)
    {
        return "boss";
    }
    if (kind != PlaceKind::Fight && kind != PlaceKind::HardFight)
    {
        return "";
    }
    const int zone = static_cast<int>(zoneOf(level));
    const int hard = kind == PlaceKind::HardFight ? 1 : 0;
    return "rats_" + std::to_string(zone * 2 + hard + 1);
}

Map line(const std::vector<PlaceKind>& kinds)
{
    Map map;
    const int first = LEVELS - static_cast<int>(kinds.size()) + 1;
    for (int level = 1; level < first; ++level)
    {
        const int next = level + 1 < first ? LINE_COLUMN - 1 : LINE_COLUMN;
        map.places.push_back({level, LINE_COLUMN - 1, PlaceKind::Camp,
                              {next}, ""});
    }
    for (int level = first; level <= LEVELS; ++level)
    {
        const PlaceKind kind = kinds[static_cast<std::size_t>(level - first)];
        map.places.push_back({level, LINE_COLUMN, kind, {LINE_COLUMN},
                              ratEncounter(kind, level)});
    }
    map.places.push_back({BOSS_LEVEL, BOSS_COLUMN, PlaceKind::Boss, {},
                          ratEncounter(PlaceKind::Boss, BOSS_LEVEL)});
    return map;
}

// A move that hits the hero this hard
static MoveDef biteOf(int amount)
{
    return {.id = "bite", .name = "Bite", .kind = MoveKind::Attack,
            .effects = {{.kind = EffectKind::Damage, .amount = amount,
                         .target = Target::Hero}}};
}

// An outcome of this kind, with this amount, and for AddCard the card and
// for GainFind the find with this id, which the book's Outcome keeps in one
// field, id, where ours has a field for each
static Outcome outcome(OutcomeKind kind, int amount = 0,
                       const std::string& id = "")
{
    Outcome made{kind, amount};
    (kind == OutcomeKind::AddCard ? made.card : made.find) = id;
    return made;
}

// The book's testCatalog(), which runCatalog() starts from: the data's
// cards, enemies and finds, plus a dummy with 20 health that never moves.
// Our testCatalog() has more made-up things besides
static Catalog bookTestCatalog()
{
    Catalog catalog = starterCatalog();
    EnemyDef dummy;
    dummy.id = "dummy";
    dummy.name = "Dummy";
    dummy.health = 20;
    catalog.enemies[dummy.id] = dummy;
    return catalog;
}

Catalog runCatalog()
{
    Catalog catalog = bookTestCatalog();
    catalog.enemies["rat"] = {.id = "rat", .name = "Rat", .health = 1,
                              .moves = {biteOf(1)}, .pattern = {"bite"}};
    catalog.enemies["biter"] = {.id = "biter", .name = "Biter",
                                .health = 30, .moves = {biteOf(3)},
                                .pattern = {"bite"}};

    catalog.encounters.clear();
    int number = 0;
    for (Zone zone : {Zone::Upper, Zone::Flooded, Zone::Deep})
    {
        for (PlaceKind kind : {PlaceKind::Fight, PlaceKind::HardFight})
        {
            std::string id = "rats_" + std::to_string(++number);
            catalog.encounters[id] = {id, zone, kind, {"rat"}};
        }
    }
    catalog.encounters["boss"] = {"boss", Zone::Deep, PlaceKind::Boss,
                                  {"rat"}};

    const std::pair<const char*, Rarity> offeredCards[] = {
        {"jab", Rarity::Common},         {"kick", Rarity::Common},
        {"hook", Rarity::Uncommon},      {"elbow", Rarity::Uncommon},
        {"haymaker", Rarity::Rare},      {"uppercut", Rarity::Rare}};
    for (const auto& [id, rarity] : offeredCards)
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
         {"Leave one", {outcome(OutcomeKind::LeaveCard)}},
         {"Mend one", {outcome(OutcomeKind::MendCard)}}}};
    return catalog;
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

std::vector<std::string> findsHeld(const std::vector<Find>& finds)
{
    std::vector<std::string> ids;
    for (const Find& find : finds)
    {
        if (!find.broken)
        {
            ids.push_back(find.id);
        }
    }
    return ids;
}

bool over(const RunState& state)
{
    return state.phase == RunPhase::Won || state.phase == RunPhase::Lost;
}

bool won(const RunState& state)
{
    return state.phase == RunPhase::Won;
}

std::vector<std::string> offered(const std::vector<Ware>& wares)
{
    std::vector<std::string> ids;
    for (const Ware& ware : wares)
    {
        if (!ware.sold)
        {
            ids.push_back(ware.id);
        }
    }
    return ids;
}

std::vector<int> prices(const std::vector<Ware>& wares)
{
    std::vector<int> all;
    for (const Ware& ware : wares)
    {
        if (!ware.sold)
        {
            all.push_back(ware.price);
        }
    }
    return all;
}

int removePrice(const Stock& stock)
{
    return stock.left ? 0 : stock.leavePrice;
}

std::vector<bool> optionsOpen(const Catalog& catalog, const Run& run)
{
    std::vector<bool> open;
    const DiscoveryDef* discovery =
        catalog.findDiscovery(run.state().discovery);
    if (discovery == nullptr)
    {
        return open;
    }
    const int cards = static_cast<int>(run.state().deck.size());
    for (int option = 0;
         option < static_cast<int>(discovery->options.size()); ++option)
    {
        bool allowed = run.canApply(Choice::option(option));
        for (int card = 0; card < cards && !allowed; ++card)
        {
            allowed = run.canApply(Choice::option(option, card));
        }
        open.push_back(allowed);
    }
    return open;
}

std::string expeditionLog(const Catalog& catalog, const Run& run)
{
    std::string log;
    for (const std::string& line :
         screen::run::RunEndScreen::logLines(run, catalog))
    {
        log += line + "\n";
    }
    return log;
}

std::vector<int> below(const Map& map, const Place& place)
{
    std::vector<int> places;
    for (const int column : place.next)
    {
        int found = -1;
        for (std::size_t i = 0; i < map.places.size(); ++i)
        {
            if (map.places[i].level == place.level + 1 &&
                map.places[i].column == column)
            {
                found = static_cast<int>(i);
            }
        }
        places.push_back(found);
    }
    return places;
}
