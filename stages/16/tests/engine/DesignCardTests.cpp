// Our own tests of the design's other cards, from Heavy Hammer to Night
// Eyes, as data/cards.json has them: each is the design's, and each plays
// in a fight with the real data. The contracts test the rules with cards
// like these that they make up, so only these would see the data drift from
// the design. The rarities are our own picks, since the design gives none
#include <cstdint>   // std::uint32_t, for seeds
#include <string>    // std::string, for ids and texts
#include <vector>    // std::vector, for the cards and decks
#include "content/Load.h"
#include "doctest/doctest.h"
#include "rules/StarterFight.h"
#include "../contracts/TestHelpers.h"

using namespace rules;

namespace
{

// What the design says a card is, and does, as the data's helpers write
// its effects, triggers and perks
struct DesignCard
{
    std::string id;
    std::string name;
    CardKind kind;
    Rarity rarity;
    int cost;
    std::string text;
    std::string effects;
    bool usedUp;
    bool kept;
    std::string triggers;
    std::string perks;
};

// The design's other cards, in its order
std::vector<DesignCard> designCards()
{
    using K = CardKind;
    using R = Rarity;
    return {
        {"heavy_hammer", "Heavy Hammer", K::Attack, R::Common, 2,
         "Deal 11 damage", "damage 11 x1 at chosen", false, false, "", ""},
        {"thrown_rock", "Thrown Rock", K::Attack, R::Common, 0,
         "Deal 3 damage to a random enemy", "damage 3 x1 at random_enemy",
         false, false, "", ""},
        {"chisel_strike", "Chisel Strike", K::Attack, R::Common, 1,
         "Deal 3 damage and apply 3 Bleed",
         "damage 3 x1 at chosen; apply_status 3 x1 at chosen bleed", false,
         false, "", ""},
        {"blind_swing", "Blind Swing", K::Attack, R::Uncommon, 1,
         "Deal 5 damage, or 12 in the Dark",
         "damage 5 x1 at chosen if not_dark; damage 12 x1 at chosen if "
         "in_dark",
         false, false, "", ""},
        {"rockfall", "Rockfall", K::Attack, R::Uncommon, 3,
         "Deal 9 damage to every enemy, and lose 2 Light",
         "damage 9 x1 at all_enemies; change_light -2 x1 at self", false,
         false, "", ""},
        {"rope_line", "Rope Line", K::Skill, R::Common, 1,
         "Gain 3 Guard, then draw a card",
         "guard 3 x1 at self; draw 1 x1 at self", false, false, "", ""},
        {"lamp_oil", "Lamp Oil", K::Skill, R::Common, 1,
         "Gain 3 Light. Used up", "change_light 3 x1 at self", true, false,
         "", ""},
        {"flare", "Flare", K::Skill, R::Uncommon, 1,
         "Set the Light to 10, and every enemy is Exposed for 1 turn. Used "
         "up",
         "set_light 10 x1 at self; apply_status 1 x1 at all_enemies exposed",
         true, false, "", ""},
        {"douse", "Douse", K::Skill, R::Uncommon, 0,
         "Set the Light to 0, and gain 2 Stamina",
         "set_light 0 x1 at self; gain_stamina 2 x1 at self", false, false,
         "", ""},
        {"chalk_the_wall", "Chalk the Wall", K::Skill, R::Common, 0,
         "Gain 2 Guard. Kept", "guard 2 x1 at self", false, true, "", ""},
        {"belay_rig", "Belay Rig", K::Gear, R::Uncommon, 2,
         "At the start of each of your turns, gain 3 Guard", "", false, false,
         "turn_start: guard 3 x1 at self", ""},
        {"night_eyes", "Night Eyes", K::Gear, R::Rare, 2,
         "The Dark's extra damage no longer hits you, and in the Dark your "
         "hits deal 2 more",
         "", false, false, "", "ignore_dark_damage, dark_hits_harder 2"}};
}

}

TEST_CASE("The design's other cards are in the data, as the design has them")
{
    const Catalog catalog = starterCatalog();
    for (const DesignCard& expected : designCards())
    {
        CAPTURE(expected.id);
        const CardDef* card = catalog.findCard(expected.id);
        REQUIRE(card != nullptr);
        CHECK(card->name == expected.name);
        CHECK(card->kind == expected.kind);
        CHECK(card->rarity == expected.rarity);
        CHECK(card->cost == expected.cost);
        CHECK(card->text == expected.text);
        CHECK(effectsText(card->effects) == expected.effects);
        CHECK(card->usedUp == expected.usedUp);
        CHECK(card->kept == expected.kept);
        CHECK(triggersText(card->triggers) == expected.triggers);
        CHECK(perksText(card->perks) == expected.perks);
    }

    // and so are the starting deck's three. Other cards may join them, as
    // the content builder adds the rest of the pool, so the total isn't
    // checked
    for (const std::string id : {"pick_swing", "brace", "trim_the_wick"})
    {
        CAPTURE(id);
        CHECK(catalog.findCard(id) != nullptr);
    }
}

TEST_CASE("A design card is played at an enemy only when it's aimed at one")
{
    // Thrown Rock and Rockfall deal damage, but to enemies the card doesn't
    // choose, so they're played at none
    const Catalog catalog = starterCatalog();
    for (const DesignCard& design : designCards())
    {
        CAPTURE(design.id);
        const bool aimed = design.effects.find("at chosen") !=
                           std::string::npos;
        CHECK(needsTarget(*catalog.findCard(design.id)) == aimed);
    }
    CHECK_FALSE(needsTarget(*catalog.findCard("thrown_rock")));
    CHECK_FALSE(needsTarget(*catalog.findCard("rockfall")));
    CHECK(needsTarget(*catalog.findCard("blind_swing")));
}

TEST_CASE("One of every card plays against the Drip Bats, and adds up")
{
    // The deck the game offers as one of every card, unshuffled and played
    // the simplest way, to the fight's end
    const content::Content& data = realData();
    REQUIRE(data.problems.empty());
    const FightSetup setup = setupWith(
        deckCards(Deck::EveryCard, data.catalog, data.tuning.startingDeck),
        {"drip_bat", "drip_bat"});
    Fight fight(data.catalog, setup);
    playSimply(fight);
    CHECK(fight.state().over);
    checkEventsAddUp(fight, setup);

    // No card was lost or copied: each is in play, used up, or in a pile
    const FightState& state = fight.state();
    CHECK(state.inPlay.size() + state.usedUpPile.size() +
              state.discardPile.size() + state.hand.size() +
              state.drawPile.size() ==
          setup.deck.size());
}

TEST_CASE("Every card with each find, shuffled many ways, ends and adds up")
{
    // Each foe, with one of every card and each of the real finds or none,
    // played the simplest way, as the game could begin them. Every fight
    // ends, and its events add up to its state. Each pair of a foe and a
    // find has two seeds of its own, so the seeds still cover many shuffles
    // while the fights grow only with the cards plus the finds, not with
    // them multiplied by a dozen seeds, and the test stays quick as the
    // pool grows
    const content::Content& data = realData();
    REQUIRE(data.problems.empty());
    std::vector<std::vector<std::string>> findSets = {{}};
    for (const auto& entry : data.catalog.finds)
    {
        findSets.push_back({entry.first});
    }
    constexpr std::uint32_t SEEDS_EACH = 2;
    std::uint32_t firstSeed = 1;
    for (const Foe foe : FOES)
    {
        for (const std::vector<std::string>& finds : findSets)
        {
            const std::uint32_t lastSeed = firstSeed + SEEDS_EACH - 1;
            for (std::uint32_t seed = firstSeed; seed <= lastSeed; ++seed)
            {
                const std::string find = finds.empty() ? "none" : finds[0];
                CAPTURE(find);
                CAPTURE(seed);
                const FightSetup setup = starterFight(
                    FightStart{foe, Deck::EveryCard, finds}, data.catalog,
                    data.tuning.startingDeck, data.tuning.startingHealth,
                    seed);
                Fight fight(data.catalog, setup);
                playSimply(fight);
                CHECK(fight.state().over);
                checkEventsAddUp(fight, setup);
            }
            firstSeed = lastSeed + 1;
        }
    }
}

TEST_CASE("The real Night Eyes and Belay Rig do what the design says")
{
    // In the Dark, Night Eyes makes a Pick Swing deal 7, and keeps the
    // Crawler's Bite to its own 6
    const content::Content& data = realData();
    REQUIRE(data.problems.empty());
    std::vector<std::string> deck = {"night_eyes", "pick_swing"};
    for (const std::string& id : copies("brace", 8))
    {
        deck.push_back(id);
    }
    FightSetup dark = setupWith(deck, {"pale_crawler"});
    dark.light = 0;
    Fight eyes(data.catalog, dark);
    REQUIRE(eyes.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(eyes.apply(Choice::play(0, 0)));
    CHECK(eyes.state().enemies[0].health == 24 - 7);
    REQUIRE(eyes.apply(Choice::endTurn()));
    CHECK(eyes.state().health == 50 - 6);
    checkEventsAddUp(eyes, dark);

    // Belay Rig, played on the first turn, gives 3 Guard as the second
    // starts, once the Bite has landed
    deck[0] = "belay_rig";
    const FightSetup rigged = setupWith(deck, {"pale_crawler"});
    Fight rig(data.catalog, rigged);
    REQUIRE(rig.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(rig.apply(Choice::endTurn()));
    CHECK(rig.state().health == 50 - 6);
    CHECK(rig.state().guard == 3);
    CHECK(rig.state().inPlay == std::vector<Card>{{"belay_rig", 0}});
    checkEventsAddUp(rig, rigged);
}
