// Chapter 14's tests: every number explains itself in its parts, and the
// dev screen's commands are choices that records keep
#include <cstdint>   // std::uint64_t, for a fight's hash
#include <string>    // std::string, for a record's text
#include <vector>    // std::vector, for parts and hands
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

// The cards and enemies these tests need, made in code
static Catalog partsCatalog()
{
    Catalog catalog = testCatalog();
    auto skill = [&](const char* id, Effect effect)
    {
        catalog.cards[id] = {.id = id, .name = id, .kind = CardKind::Skill,
                             .cost = 0, .effects = {effect}};
    };
    skill("rattle", {.kind = EffectKind::ApplyStatus, .amount = 2,
                     .status = Status::Shaken});
    skill("expose", {.kind = EffectKind::ApplyStatus, .amount = 1,
                     .status = Status::Exposed});
    skill("plant_feet", {.kind = EffectKind::ApplyStatus, .amount = 1,
                         .target = Target::Self, .status = Status::Footing});
    skill("bloodletting", {.kind = EffectKind::ApplyStatus, .amount = 4,
                           .target = Target::Self, .status = Status::Bleed});
    catalog.cards["night_eyes"] = {
        .id = "night_eyes", .name = "Night Eyes", .kind = CardKind::Gear,
        .cost = 0,
        .perks = {{.kind = PerkKind::IgnoreDarkDamage},
                  {.kind = PerkKind::DarkHitsHarder, .amount = 2}}};

    auto biter = [&](const char* id, int bite)
    {
        EnemyDef enemy{.id = id, .name = id, .health = 30};
        enemy.moves = {{.id = "bite", .name = "Bite",
                        .kind = MoveKind::Attack,
                        .effects = {{.kind = EffectKind::Damage,
                                     .amount = bite,
                                     .target = Target::Hero}}}};
        enemy.pattern = {"bite"};
        catalog.enemies[enemy.id] = enemy;
    };
    biter("biter", 3);
    biter("nibbler", 1);
    return catalog;
}

// The last hit on the hero or on the enemy at this place
static const Event* lastHitOn(const Fight& fight, int who)
{
    const std::vector<Event>& events = fight.events();
    for (auto event = events.rbegin(); event != events.rend(); ++event)
    {
        if (event->kind == EventKind::Damaged && event->who == who)
        {
            return &*event;
        }
    }
    return nullptr;
}

// A part of each kind, to compare with
static Part base(int amount)
{
    return {.kind = PartKind::Base, .amount = amount};
}

static Part status(Status which, int amount)
{
    return {.kind = PartKind::Status, .amount = amount, .status = which};
}

// The parts of numbers

TEST_CASE("A plain hit has one part, the effect's own amount")
{
    Catalog catalog = partsCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 10)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const Event* hit = lastHitOn(fight, 0);
    REQUIRE(hit != nullptr);
    CHECK(hit->parts == std::vector<Part>{base(5)});
}

TEST_CASE("A frenzied bat's Might shows in its intention and its hit")
{
    Catalog catalog = partsCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 10),
                                   {"drip_bat", "drip_bat"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const std::vector<Part> parts{base(3), status(Status::Might, 2)};
    CHECK(fight.seenIntention(1).amount == 5);
    CHECK(fight.seenIntention(1).parts == parts);

    REQUIRE(fight.apply(Choice::endTurn()));
    const Event* hit = lastHitOn(fight, HERO);
    REQUIRE(hit != nullptr);
    CHECK(hit->parts == parts);
}

TEST_CASE("Shaken takes 2 off, and the floor stops a hit going below 0")
{
    Catalog catalog = partsCatalog();
    std::vector<std::string> deck = copies("brace", 9);
    deck.insert(deck.begin(), "rattle");
    Fight fight(catalog, setupWith(deck, {"nibbler"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const std::vector<Part> parts{base(1), status(Status::Shaken, -2),
                                  {.kind = PartKind::Floor, .amount = 1}};
    CHECK(fight.seenIntention(0).amount == 0);
    CHECK(fight.seenIntention(0).parts == parts);

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 50);
    const Event* hit = lastHitOn(fight, HERO);
    REQUIRE(hit != nullptr);
    CHECK(hit->parts == parts);
}

TEST_CASE("Exposed adds its 2 as a part of the hit")
{
    Catalog catalog = partsCatalog();
    std::vector<std::string> deck = copies("pick_swing", 9);
    deck.insert(deck.begin(), "expose");
    Fight fight(catalog, setupWith(deck));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const Event* hit = lastHitOn(fight, 0);
    REQUIRE(hit != nullptr);
    CHECK(hit->parts ==
          std::vector<Part>{base(5), status(Status::Exposed, 2)});
}

TEST_CASE("In the Dark, an enemy's hit has the Dark's 2 as a part")
{
    Catalog catalog = partsCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"biter"});
    setup.light = 0;
    Fight fight(catalog, setup);
    CHECK(fight.seenIntention(0).parts.empty());
    REQUIRE(fight.apply(Choice::endTurn()));
    const Event* hit = lastHitOn(fight, HERO);
    REQUIRE(hit != nullptr);
    CHECK(hit->parts ==
          std::vector<Part>{base(3), {.kind = PartKind::Dark, .amount = 2}});
}

TEST_CASE("Night Eyes adds its part to the hero's hits, and stops the Dark's")
{
    Catalog catalog = partsCatalog();
    std::vector<std::string> deck = copies("pick_swing", 9);
    deck.insert(deck.begin(), "night_eyes");
    FightSetup setup = setupWith(deck, {"biter"});
    setup.light = 0;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const Event* swing = lastHitOn(fight, 0);
    REQUIRE(swing != nullptr);
    const Part eyes{.kind = PartKind::Perk, .amount = 2, .id = "night_eyes"};
    CHECK(swing->parts == std::vector<Part>{base(5), eyes});

    REQUIRE(fight.apply(Choice::endTurn()));
    const Event* bite = lastHitOn(fight, HERO);
    REQUIRE(bite != nullptr);
    CHECK(bite->parts == std::vector<Part>{base(3)});
}

TEST_CASE("Guard gained shows its Footing as a part")
{
    Catalog catalog = partsCatalog();
    std::vector<std::string> deck = copies("brace", 9);
    deck.insert(deck.begin(), "plant_feet");
    Fight fight(catalog, setupWith(deck));
    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.apply(Choice::play(0)));
    const Event* gained = lastEvent(fight, EventKind::GuardGained);
    REQUIRE(gained != nullptr);
    CHECK(gained->amount == 5);
    CHECK(gained->parts ==
          std::vector<Part>{base(4), status(Status::Footing, 1)});
}

TEST_CASE("Bleed's loss of health has one part, the Bleed")
{
    Catalog catalog = partsCatalog();
    std::vector<std::string> deck = copies("brace", 9);
    deck.insert(deck.begin(), "bloodletting");
    Fight fight(catalog, setupWith(deck));
    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.apply(Choice::endTurn()));
    const Event* bled = lastHitOn(fight, HERO);
    REQUIRE(bled != nullptr);
    CHECK(bled->amount == 4);
    CHECK(bled->parts == std::vector<Part>{status(Status::Bleed, 4)});
}

TEST_CASE("An intention shows its parts only in the Bright")
{
    Catalog catalog = partsCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"biter"});
    setup.light = 3;
    Fight fight(catalog, setup);
    CHECK(fight.seenIntention(0).amount == 0);
    CHECK(fight.seenIntention(0).parts.empty());
}

// Where numbers come from

TEST_CASE("A hit and a Guard say who dealt them, and with what")
{
    Catalog catalog = partsCatalog();
    std::vector<std::string> deck = copies("brace", 8);
    deck.insert(deck.begin(), {"pick_swing", "bloodletting"});
    Fight fight(catalog, setupWith(deck, {"biter"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const Event* swing = lastHitOn(fight, 0);
    REQUIRE(swing != nullptr);
    CHECK(swing->by == HERO);
    CHECK(swing->id == "pick_swing");

    REQUIRE(fight.apply(Choice::play(1)));
    const Event* gained = lastEvent(fight, EventKind::GuardGained);
    REQUIRE(gained != nullptr);
    CHECK(gained->by == HERO);
    CHECK(gained->id == "brace");

    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.apply(Choice::endTurn()));
    const Event* bite = nullptr;
    const Event* bled = nullptr;
    for (const Event& event : fight.events())
    {
        if (event.kind == EventKind::Damaged && event.who == HERO)
        {
            (event.by == HERO ? bled : bite) = &event;
        }
    }
    REQUIRE(bled != nullptr);
    CHECK(bled->id.empty());
    REQUIRE(bite != nullptr);
    CHECK(bite->by == 0);
    CHECK(bite->id == "bite");
}

TEST_CASE("A find's hit is by the hero, with the find")
{
    Catalog catalog = partsCatalog();
    catalog.finds["ember"] = {
        .id = "ember", .name = "Ember",
        .triggers = {{.moment = Moment::FightStart,
                      .effects = {{.kind = EffectKind::Damage, .amount = 2,
                                   .target = Target::AllEnemies}}}}};
    FightSetup setup = setupWith(copies("brace", 10));
    setup.finds = {"ember"};
    Fight fight(catalog, setup);
    const Event* hit = lastHitOn(fight, 0);
    REQUIRE(hit != nullptr);
    CHECK(hit->by == HERO);
    CHECK(hit->id == "ember");
}

TEST_CASE("An intention names its move, but only in the Bright")
{
    Catalog catalog = partsCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"biter"});
    Fight lit(catalog, setup);
    CHECK(lit.seenIntention(0).move == "bite");

    setup.light = 3;
    Fight dim(catalog, setup);
    CHECK(dim.seenIntention(0).move.empty());
}

// The dev screen's commands

TEST_CASE("The dev screen gives a new copy of a card, into the hand")
{
    Catalog catalog = partsCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10)));
    CHECK_FALSE(fight.canApply(Choice::giveCard("no_such_card")));
    REQUIRE(fight.apply(Choice::giveCard("pick_swing")));
    const std::vector<Card>& hand = fight.state().hand;
    REQUIRE(hand.size() == 6);
    CHECK(hand.back().id == "pick_swing");
    CHECK(hand.back().number > 10);
    CHECK(lastEvent(fight, EventKind::CardAdded) != nullptr);
    CHECK(fight.choices().back() == Choice::giveCard("pick_swing"));
}

TEST_CASE("The dev screen sets the hero's health, from 1 to their most")
{
    Catalog catalog = partsCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10)));
    CHECK_FALSE(fight.apply(Choice::setHealth(0)));
    CHECK_FALSE(fight.apply(Choice::setHealth(51)));
    REQUIRE(fight.apply(Choice::setHealth(7)));
    CHECK(fight.state().health == 7);
    const Event* set = lastEvent(fight, EventKind::HealthSet);
    REQUIRE(set != nullptr);
    CHECK(set->amount == 7);
}

TEST_CASE("A record keeps the dev screen's commands, as dev lines")
{
    Record record{RULES_VERSION, 42,
                  {Choice::giveCard("brace"), Choice::setHealth(7),
                   Choice::play(0), Choice::endTurn()}};
    const std::string text = toText(record);
    CHECK(text.find("\ndev give brace\n") != std::string::npos);
    CHECK(text.find("\ndev health 7\n") != std::string::npos);
    Record back;
    REQUIRE(fromText(text, back));
    CHECK(back.choices == record.choices);

    CHECK_FALSE(fromText("record 1 seed 42\ndev give\n", back));
    CHECK_FALSE(fromText("record 1 seed 42\ndev health x\n", back));
    CHECK_FALSE(fromText("record 1 seed 42\ndev fly 3\n", back));
}

TEST_CASE("A fight with dev commands replays the same from its record")
{
    Catalog catalog = partsCatalog();
    Fight fight(catalog, firstFight());
    REQUIRE(fight.apply(Choice::giveCard("brace")));
    REQUIRE(fight.apply(Choice::setHealth(20)));
    playSimply(fight);
    Record record{RULES_VERSION, fight.seed(), fight.choices()};
    Record read;
    REQUIRE(fromText(toText(record), read));

    Fight again(catalog, firstFight());
    REQUIRE(replay(again, read));
    CHECK(again.hash() == fight.hash());
}

TEST_CASE("A dev command can be taken back, since it shows nothing new")
{
    Catalog catalog = partsCatalog();
    FightSetup setup = setupWith(copies("brace", 10));
    Fight untouched(catalog, setup);
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::giveCard("pick_swing")));
    CHECK(fight.canTakeBack() == TakeBack::Yes);
    REQUIRE(fight.takeBack());
    CHECK(fight.hash() == untouched.hash());
}
