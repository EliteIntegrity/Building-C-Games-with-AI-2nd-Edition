#include "Fingerprint.h"
#include <string>    // std::string, for the text the hash is taken of
#include <vector>    // std::vector, for effects, moves, triggers and ids
#include "Words.h"
#include "rules/Hash.h"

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
                yesOrNo(card.usedUp) + " kept " + yesOrNo(card.kept) + "\n";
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

}

std::uint64_t fingerprintOf(const rules::Catalog& catalog,
                            const Tuning& tuning)
{
    const std::string text =
        cardsText(catalog) + enemiesText(catalog) + "tuning startingHealth " +
        std::to_string(tuning.startingHealth) + "\n" +
        idsText("startingDeck", tuning.startingDeck) + findsText(catalog);
    return rules::fnv1a(text);
}

}
