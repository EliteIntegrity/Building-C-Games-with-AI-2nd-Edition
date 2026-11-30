// Chapter 14's tests: every number explains itself in its parts, and the
// dev screen's commands are choices that records keep
#include <cstdint>   // std::uint64_t, for a fight's hash
#include <optional>  // std::optional, for what Record::fromText() gives back
#include <string>    // std::string, for a record's text
#include <vector>    // std::vector, for parts and hands
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

// Ours plays a card that takes no target with Choice::play(card, NO_TARGET),
// and sets the hero's health with Choice::setHealth(amount, NO_TARGET), where
// the book's leaves the NO_TARGET out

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
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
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
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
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
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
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
    // The book's Intention has 0 for a number the lamp hides, and ours
    // leaves it out
    CHECK_FALSE(fight.seenIntention(0).amount.has_value());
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

    REQUIRE(fight.apply(Choice::play(1, NO_TARGET)));
    const Event* gained = lastEvent(fight, EventKind::GuardGained);
    REQUIRE(gained != nullptr);
    CHECK(gained->by == HERO);
    CHECK(gained->id == "brace");

    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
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
    // A number no card in the deck has. Ours numbers the deck's 10 cards
    // from 0, so 0 to 9, where the book's numbers them from 1, so 1 to 10
    CHECK(hand.back().number > 9);
    CHECK(lastEvent(fight, EventKind::CardAdded) != nullptr);
    CHECK(fight.choices().back() == Choice::giveCard("pick_swing"));
}

TEST_CASE("The dev screen sets the hero's health, from 1 to their most")
{
    Catalog catalog = partsCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10)));
    CHECK_FALSE(fight.apply(Choice::setHealth(0, NO_TARGET)));
    CHECK_FALSE(fight.apply(Choice::setHealth(51, NO_TARGET)));
    REQUIRE(fight.apply(Choice::setHealth(7, NO_TARGET)));
    CHECK(fight.state().health == 7);
    const Event* set = lastEvent(fight, EventKind::HealthSet);
    REQUIRE(set != nullptr);
    CHECK(set->amount == 7);
}

TEST_CASE("A record keeps the dev screen's commands, as dev lines")
{
    Record record{RULES_VERSION, 42,
                  {Choice::giveCard("brace"), Choice::setHealth(7, NO_TARGET),
                   Choice::play(0, NO_TARGET), Choice::endTurn()}};
    // Ours writes each dev command as a line of its own, as the book's does,
    // but with no "dev" in front: "give brace" and "health 7", where the
    // book's writes "dev give brace" and "dev health 7"
    const std::string text = record.toText();
    CHECK(text.find("\ngive brace\n") != std::string::npos);
    CHECK(text.find("\nhealth 7\n") != std::string::npos);

    // Ours gives back the record it reads, or nothing, where the book's
    // fills in a record it's given, and says whether it could
    std::optional<Record> back = Record::fromText(text);
    REQUIRE(back.has_value());
    CHECK(back->choices == record.choices);

    // Ours puts the version and the seed on lines of their own, where the
    // book's first line is "record 1 seed 42". With no "dev" in front, the
    // book's "dev fly 3", a dev command there's no such thing as, is ours
    // "fly 3", a line there's no such choice as
    CHECK_FALSE(Record::fromText("version 1\nseed 42\ngive\n").has_value());
    CHECK_FALSE(Record::fromText("version 1\nseed 42\nhealth x\n").has_value());
    CHECK_FALSE(Record::fromText("version 1\nseed 42\nfly 3\n").has_value());
}

TEST_CASE("A fight with dev commands replays the same from its record")
{
    Catalog catalog = partsCatalog();
    Fight fight(catalog, firstFight(42));
    REQUIRE(fight.apply(Choice::giveCard("brace")));
    REQUIRE(fight.apply(Choice::setHealth(20, NO_TARGET)));
    playSimply(fight);
    Record record{RULES_VERSION, fight.seed(), fight.choices()};
    std::optional<Record> read = Record::fromText(record.toText());
    REQUIRE(read.has_value());

    Fight again(catalog, firstFight(42));
    REQUIRE(replay(again, *read));
    CHECK(again.hash() == fight.hash());
}

// Ours says why the last choice can't be taken back with takeBackRefusal(),
// whose reason is None when it can, where the book's canTakeBack() gives
// TakeBack::Yes, as Chapter12UndoTests.cpp says
TEST_CASE("A dev command can be taken back, since it shows nothing new")
{
    Catalog catalog = partsCatalog();
    FightSetup setup = setupWith(copies("brace", 10));
    Fight untouched(catalog, setup);
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::giveCard("pick_swing")));
    CHECK(fight.takeBackRefusal().reason == TakeBackReason::None);
    REQUIRE(fight.takeBack());
    CHECK(fight.hash() == untouched.hash());
}
