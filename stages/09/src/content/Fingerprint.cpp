#include "Fingerprint.h"
#include <string>    // std::string, for the text the hash is taken of
#include <vector>    // std::vector, for effects, moves and ids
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

// Effects, in order: how many, and each one's fields, a line each
std::string effectsText(const std::vector<rules::Effect>& effects)
{
    std::string text = "effects " + std::to_string(effects.size()) + "\n";
    for (const rules::Effect& effect : effects)
    {
        text += "effect " + wordFor(effect.kind, EFFECT_KINDS) + " amount " +
                std::to_string(effect.amount) + " times " +
                std::to_string(effect.times) + " target " +
                wordFor(effect.target, CARD_TARGETS) + "\n";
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
                std::to_string(card.cost) + "\n";
        text += effectsText(card.effects);
    }
    return text;
}

// Every field of every enemy and its moves, by id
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
        idsText("startingDeck", tuning.startingDeck);
    return rules::fnv1a(text);
}

}
