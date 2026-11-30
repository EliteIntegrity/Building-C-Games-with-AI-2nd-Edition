// chapter16Catalog(), and the made-up things in it, as Chapter16Helpers.h
// lists them, with the helpers that change which discoveries and cards it
// has
#include <algorithm>   // std::find, for the cards that stay offered
#include "Chapter16Helpers.h"

using namespace rules;

namespace
{

// Adds a made-up card of this rarity with these effects
void addCard(Catalog& catalog, const std::string& id, const std::string& name,
             const std::string& text, CardKind kind, Rarity rarity, int cost,
             const std::vector<Effect>& effects)
{
    CardDef card;
    card.id = id;
    card.name = name;
    card.text = text;
    card.kind = kind;
    card.rarity = rarity;
    card.cost = cost;
    card.effects = effects;
    catalog.cards[id] = card;
}

// Adds a made-up encounter against these enemies, from left to right
void addEncounter(Catalog& catalog, const std::string& id, Zone zone,
                  PlaceKind kind, const std::vector<std::string>& enemies)
{
    EncounterDef encounter;
    encounter.id = id;
    encounter.zone = zone;
    encounter.kind = kind;
    encounter.enemies = enemies;
    catalog.encounters[id] = encounter;
}

// An outcome of this kind and amount, with this card or find
Outcome outcome(OutcomeKind kind, int amount = 0, const std::string& card = "",
                const std::string& find = "")
{
    return Outcome{kind, amount, card, find};
}

// Adds a made-up discovery with these options
void addDiscovery(Catalog& catalog, const std::string& id,
                  const std::string& name,
                  const std::vector<OptionDef>& options)
{
    DiscoveryDef discovery;
    discovery.id = id;
    discovery.name = name;
    discovery.text = "The scene at " + name;
    discovery.options = options;
    catalog.discoveries[id] = discovery;
}

// Adds the mended forms of the starting three, and names each as its card's
void addMendedForms(Catalog& catalog)
{
    using K = CardKind;
    addCard(catalog, "sharp_swing", "Sharp Swing", "Deal 8 damage",
            K::Attack, Rarity::Mended, 1,
            {Effect{EffectKind::Damage, 8, 1, Target::Chosen}});
    addCard(catalog, "firm_brace", "Firm Brace", "Gain 7 Guard", K::Skill,
            Rarity::Mended, 1,
            {Effect{EffectKind::Guard, 7, 1, Target::Self}});
    addCard(catalog, "bright_wick", "Bright Wick",
            "Gain 2 Light, then draw a card", K::Skill, Rarity::Mended, 0,
            {Effect{EffectKind::ChangeLight, 2, 1, Target::Self},
             Effect{EffectKind::Draw, 1, 1, Target::Self}});
    catalog.cards.at("pick_swing").mended = "sharp_swing";
    catalog.cards.at("brace").mended = "firm_brace";
    catalog.cards.at("trim_the_wick").mended = "bright_wick";
}

// Adds the encounters, three to a zone, and the boss
void addEncounters(Catalog& catalog)
{
    using P = PlaceKind;
    addEncounter(catalog, "upper_husk", Zone::Upper, P::Fight, {"husk"});
    addEncounter(catalog, "upper_moth", Zone::Upper, P::Fight, {"moth"});
    addEncounter(catalog, "upper_pair", Zone::Upper, P::HardFight,
                 {"husk", "husk"});
    addEncounter(catalog, "flooded_husk", Zone::Flooded, P::Fight, {"husk"});
    addEncounter(catalog, "flooded_pair", Zone::Flooded, P::HardFight,
                 {"husk", "husk"});
    addEncounter(catalog, "deep_husk", Zone::Deep, P::Fight, {"husk"});
    addEncounter(catalog, "deep_pair", Zone::Deep, P::HardFight,
                 {"husk", "husk"});
    addEncounter(catalog, "boss_dummy", Zone::Deep, P::Boss, {"dummy"});
}

// Adds the discoveries, with every kind of outcome among their options
void addDiscoveries(Catalog& catalog)
{
    using O = OutcomeKind;
    addDiscovery(catalog, "old_camp", "The Old Camp",
                 {{"Search the packs", {outcome(O::GainFind)}},
                  {"Take their 25 silver", {outcome(O::GainSilver, 25)}}});
    addDiscovery(catalog, "narrow_squeeze", "A Narrow Squeeze",
                 {{"Squeeze through, and lose 6 health",
                   {outcome(O::LoseHealth, 6)}},
                  {"Leave something behind", {outcome(O::LeaveCard)}}});
    addDiscovery(catalog, "still_water", "Still Water",
                 {{"Wash a card in it", {outcome(O::MendCard)}},
                  {"Drink, and heal 10", {outcome(O::Heal, 10)}}});
    addDiscovery(catalog, "journal_page", "A Journal Page",
                 {{"Read it, and choose one of 3 cards",
                   {outcome(O::PickCard, 3)}},
                  {"Leave it", {}}});
    addDiscovery(catalog, "toll_gate", "The Toll Gate",
                 {{"Pay 20 silver for a Heavy Hit",
                   {outcome(O::PaySilver, 20),
                    outcome(O::AddCard, 0, "heavy_hit")}},
                  {"Turn back", {}}});
    addDiscovery(catalog, "lamp_shrine", "The Lamp Shrine",
                 {{"Trim the lamp by 2, and lose 3 health",
                   {outcome(O::TrimLamp, 2), outcome(O::LoseHealth, 3)}},
                  {"Take the helmet",
                   {outcome(O::GainFind, 0, "", "old_helmet")}},
                  {"Walk on", {}}});
}

}

Catalog chapter16Catalog()
{
    // The real data's encounters and discoveries are taken out, so that the
    // tests' own are the only ones, whatever data/ comes to hold
    Catalog catalog = testCatalog();
    catalog.encounters.clear();
    catalog.discoveries.clear();
    addMendedForms(catalog);
    addCard(catalog, "long_pick", "Long Pick", "Deal 14 damage",
            CardKind::Attack, Rarity::Rare, 2,
            {Effect{EffectKind::Damage, 14, 1, Target::Chosen}});
    addCard(catalog, "second_breath", "Second Breath", "Gain 2 Stamina",
            CardKind::Skill, Rarity::Rare, 1,
            {Effect{EffectKind::GainStamina, 2, 1, Target::Self}});
    addEncounters(catalog);
    addDiscoveries(catalog);
    return catalog;
}

Catalog withOnlyDiscovery(Catalog catalog, const std::string& id)
{
    const DiscoveryDef kept = catalog.discoveries.at(id);
    catalog.discoveries.clear();
    catalog.discoveries[id] = kept;
    return catalog;
}

Catalog withOnlyOffered(Catalog catalog, const std::vector<std::string>& ids)
{
    for (auto& [id, card] : catalog.cards)
    {
        const bool offered =
            std::find(ids.begin(), ids.end(), id) != ids.end();
        if (!offered && card.rarity != Rarity::Mended)
        {
            card.rarity = Rarity::Starter;
        }
    }
    return catalog;
}
