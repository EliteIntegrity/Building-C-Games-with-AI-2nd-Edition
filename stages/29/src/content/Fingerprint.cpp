// How fingerprintOf() writes everything the data holds as one text, field by
// field, to take its hash, as Fingerprint.h says.
#include "Fingerprint.h"
#include <string>    // std::string, for the text the hash is taken of
#include <vector>    // std::vector, for effects, moves, triggers and ids
#include "Words.h"
#include "rules/Hash.h"
#include "rules/Tuning.h"

namespace content
{

namespace
{

// Text in double quotes, with a backslash before any quote or backslash in
// it, so where one piece of text ends and the next begins is never in doubt
std::string quoted(const std::string& text)
{
    std::string written = "\"";
    for (const char letter : text)
    {
        if (letter == '"' || letter == '\\')
        {
            written += '\\';
        }
        written += letter;
    }
    return written + "\"";
}

// "yes" or "no", for true or false
const char* yesOrNo(bool value)
{
    return value ? "yes" : "no";
}

// A count of things, and then each of them, on a line of its own after
// its label. Every list is written this way, so its length is never in
// doubt either
std::string idsText(const char* label, const std::vector<std::string>& ids)
{
    std::string text = std::string(label) + " " + std::to_string(ids.size());
    for (const std::string& id : ids)
    {
        text += " " + quoted(id);
    }
    return text + "\n";
}

// Effects, in order: how many, and every field of each one, a line each
std::string effectsText(const std::vector<rules::Effect>& effects)
{
    std::string text = "effects " + std::to_string(effects.size()) + "\n";
    for (const rules::Effect& effect : effects)
    {
        text += "effect " + wordFor(effect.kind, EFFECT_KINDS) + " amount " +
                std::to_string(effect.amount) + " times " +
                std::to_string(effect.times) + " target " +
                wordFor(effect.target, CARD_TARGETS) + " status " +
                wordFor(effect.status, STATUSES) + " card " +
                quoted(effect.card) + " pile " +
                wordFor(effect.pile, PILES) + " enemy " +
                quoted(effect.enemy) + " condition " +
                wordFor(effect.condition, CONDITIONS) + " conditionAmount " +
                std::to_string(effect.conditionAmount) + "\n";
    }
    return text;
}

// Triggers, in order: how many, and each one's moment and effects
std::string triggersText(const std::vector<rules::Trigger>& triggers)
{
    std::string text = "triggers " + std::to_string(triggers.size()) + "\n";
    for (const rules::Trigger& trigger : triggers)
    {
        text += "trigger " + wordFor(trigger.moment, MOMENTS) + "\n";
        text += effectsText(trigger.effects);
    }
    return text;
}

// Perks, in order: how many, and each one's kind and amount
std::string perksText(const std::vector<rules::Perk>& perks)
{
    std::string text = "perks " + std::to_string(perks.size()) + "\n";
    for (const rules::Perk& perk : perks)
    {
        text += "perk " + wordFor(perk.kind, FIND_PERKS) + " amount " +
                std::to_string(perk.amount) + "\n";
    }
    return text;
}

// Every field of every card, by id
std::string cardsText(const rules::Catalog& catalog)
{
    std::string text = "cards " + std::to_string(catalog.cards.size()) + "\n";
    for (const auto& [id, card] : catalog.cards)
    {
        text += "card " + quoted(id) + " name " + quoted(card.name) +
                " text " + quoted(card.text) + " kind " +
                wordFor(card.kind, CARD_KINDS) + " rarity " +
                wordFor(card.rarity, RARITIES) + " cost " +
                std::to_string(card.cost) + " usedUp " +
                yesOrNo(card.usedUp) + " kept " + yesOrNo(card.kept) +
                " mended " + quoted(card.mended) + "\n";
        text += effectsText(card.effects);
        text += triggersText(card.triggers);
        text += perksText(card.perks);
    }
    return text;
}

// An enemy's chances, in order: how many, and each one's id and picks,
// with each pick's move and weight
std::string chancesText(const std::vector<rules::ChanceDef>& chances)
{
    std::string text = "chances " + std::to_string(chances.size()) + "\n";
    for (const rules::ChanceDef& chance : chances)
    {
        text += "chance " + quoted(chance.id) + " picks " +
                std::to_string(chance.picks.size());
        for (const rules::Pick& pick : chance.picks)
        {
            text += " " + quoted(pick.move) + " " +
                    std::to_string(pick.weight);
        }
        text += "\n";
    }
    return text;
}

// An enemy's rules, in order: how many, and each one's when and move
std::string rulesText(const std::vector<rules::RuleDef>& list)
{
    std::string text = "rules " + std::to_string(list.size()) + "\n";
    for (const rules::RuleDef& rule : list)
    {
        text += "rule " + wordFor(rule.when, WHENS) + " " +
                quoted(rule.move) + "\n";
    }
    return text;
}

// Every field of every enemy, its moves, triggers, chances and rules, by id
std::string enemiesText(const rules::Catalog& catalog)
{
    std::string text =
        "enemies " + std::to_string(catalog.enemies.size()) + "\n";
    for (const auto& [id, enemy] : catalog.enemies)
    {
        text += "enemy " + quoted(id) + " name " + quoted(enemy.name) +
                " health " + std::to_string(enemy.health) + "\n";
        text += "moves " + std::to_string(enemy.moves.size()) + "\n";
        for (const rules::MoveDef& move : enemy.moves)
        {
            text += "move " + quoted(move.id) + " name " + quoted(move.name) +
                    " kind " + wordFor(move.kind, MOVE_KINDS) + "\n";
            text += effectsText(move.effects);
        }
        text += idsText("pattern", enemy.pattern);
        text += triggersText(enemy.triggers);
        text += chancesText(enemy.chances);
        text += rulesText(enemy.rules);
    }
    return text;
}

// Every field of every find, its triggers and its perks, by id
std::string findsText(const rules::Catalog& catalog)
{
    std::string text = "finds " + std::to_string(catalog.finds.size()) + "\n";
    for (const auto& [id, find] : catalog.finds)
    {
        text += "find " + quoted(id) + " name " + quoted(find.name) +
                " text " + quoted(find.text) + "\n";
        text += triggersText(find.triggers);
        text += perksText(find.perks);
    }
    return text;
}

// From Chapter 16: every field of every encounter, its enemies in order,
// by id
std::string encountersText(const rules::Catalog& catalog)
{
    std::string text =
        "encounters " + std::to_string(catalog.encounters.size()) + "\n";
    for (const auto& [id, encounter] : catalog.encounters)
    {
        text += "encounter " + quoted(id) + " zone " +
                wordFor(encounter.zone, ZONES) + " kind " +
                wordFor(encounter.kind, ENCOUNTER_KINDS) + "\n";
        text += idsText("enemies", encounter.enemies);
    }
    return text;
}

// From Chapter 16: every field of every discovery, its options in order,
// and each option's outcomes in order, by id
std::string discoveriesText(const rules::Catalog& catalog)
{
    std::string text =
        "discoveries " + std::to_string(catalog.discoveries.size()) + "\n";
    for (const auto& [id, discovery] : catalog.discoveries)
    {
        text += "discovery " + quoted(id) + " name " +
                quoted(discovery.name) + " text " + quoted(discovery.text) +
                " options " + std::to_string(discovery.options.size()) +
                "\n";
        for (const rules::OptionDef& option : discovery.options)
        {
            text += "option " + quoted(option.text) + " outcomes " +
                    std::to_string(option.outcomes.size()) + "\n";
            for (const rules::Outcome& outcome : option.outcomes)
            {
                text += "outcome " + wordFor(outcome.kind, OUTCOME_KINDS) +
                        " amount " + std::to_string(outcome.amount) +
                        " card " + quoted(outcome.card) + " find " +
                        quoted(outcome.find) + "\n";
            }
        }
    }
    return text;
}

// A field's name and its number, after a space, as in " lamp 6"
std::string numberText(const char* field, int number)
{
    return std::string(" ") + field + " " + std::to_string(number);
}

// From Chapter 27: the finds a run starts with, if there are any, and
// nothing when there are none, so data that gives none, or leaves them
// out, keeps the fingerprint it had before them
std::string startingFindsText(const rules::RunTuning& run)
{
    return run.startingFinds.empty()
               ? ""
               : idsText("startingFinds", run.startingFinds);
}

// From Chapter 16: every one of the run's numbers, and every weight, and
// from Chapter 27 the starting finds
std::string runText(const rules::RunTuning& run)
{
    const rules::PlaceWeights& places = run.places;
    const rules::RarityWeights& rarities = run.rarities;
    return "run" + numberText("lamp", run.lamp) +
           numberText("restHeal", run.restHeal) +
           numberText("trim", run.trim) +
           numberText("rewardCards", run.rewardCards) +
           numberText("traderCards", run.traderCards) +
           numberText("traderFinds", run.traderFinds) +
           numberText("mapSight", run.mapSight) +
           numberText("startingSilver", run.startingSilver) +
           numberText("fightSilver", run.fightSilver) +
           numberText("hardFightSilver", run.hardFightSilver) +
           numberText("commonPrice", run.commonPrice) +
           numberText("uncommonPrice", run.uncommonPrice) +
           numberText("rarePrice", run.rarePrice) +
           numberText("findPrice", run.findPrice) +
           numberText("leavePrice", run.leavePrice) + "\nplaces" +
           numberText("fight", places.fight) +
           numberText("hardFight", places.hardFight) +
           numberText("discovery", places.discovery) +
           numberText("trader", places.trader) +
           numberText("camp", places.camp) +
           numberText("cache", places.cache) + "\nrarities" +
           numberText("common", rarities.common) +
           numberText("uncommon", rarities.uncommon) +
           numberText("rare", rarities.rare) + "\n" +
           startingFindsText(run);
}

}

std::uint64_t fingerprintOf(const rules::Catalog& catalog,
                            const Tuning& tuning)
{
    const std::string text =
        cardsText(catalog) + enemiesText(catalog) + "tuning startingHealth " +
        std::to_string(tuning.startingHealth) + "\n" +
        idsText("startingDeck", tuning.startingDeck) + runText(tuning.run) +
        findsText(catalog) + encountersText(catalog) +
        discoveriesText(catalog);
    return rules::fnv1a(text);
}

}
