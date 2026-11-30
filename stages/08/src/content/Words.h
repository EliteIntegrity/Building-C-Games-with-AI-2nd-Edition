#pragma once
#include <array>     // std::array, for each field's words
#include <cstddef>   // std::size_t, for how many words a field has
#include <optional>  // std::optional, for text that's none of the words
#include <string>    // std::string, for the words and the rules made of them
#include "rules/Card.h"
#include "rules/Effect.h"
#include "rules/Enemy.h"

namespace content
{

// One of the fixed words a field may take, as docs/DATA.md gives it, and
// what it means to the rules
template <typename Value>
struct Word
{
    const char* text;
    Value value;
};

// The words for a card's kind. Gear waits for Chapter 11, which teaches the
// rules to keep it in play
inline constexpr std::array<Word<rules::CardKind>, 2> CARD_KINDS = {{
    {"attack", rules::CardKind::Attack},
    {"skill", rules::CardKind::Skill},
}};

// The words for a card's rarity
inline constexpr std::array<Word<rules::Rarity>, 4> RARITIES = {{
    {"starter", rules::Rarity::Starter},
    {"common", rules::Rarity::Common},
    {"uncommon", rules::Rarity::Uncommon},
    {"rare", rules::Rarity::Rare},
}};

// The words for what an effect does: its do
inline constexpr std::array<Word<rules::EffectKind>, 6> EFFECT_KINDS = {{
    {"damage", rules::EffectKind::Damage},
    {"guard", rules::EffectKind::Guard},
    {"draw", rules::EffectKind::Draw},
    {"gain_stamina", rules::EffectKind::GainStamina},
    {"change_light", rules::EffectKind::ChangeLight},
    {"set_light", rules::EffectKind::SetLight},
}};

// The words for whom a card's effect is aimed at
inline constexpr std::array<Word<rules::Target>, 5> CARD_TARGETS = {{
    {"chosen", rules::Target::Chosen},
    {"self", rules::Target::Self},
    {"all_enemies", rules::Target::AllEnemies},
    {"random_enemy", rules::Target::RandomEnemy},
    {"hero", rules::Target::Hero},
}};

// The words for whom a move's effect is aimed at: a card's, but for the
// chosen enemy, since a move has none
inline constexpr std::array<Word<rules::Target>, 4> MOVE_TARGETS = {{
    {"self", rules::Target::Self},
    {"all_enemies", rules::Target::AllEnemies},
    {"random_enemy", rules::Target::RandomEnemy},
    {"hero", rules::Target::Hero},
}};

// The words for a move's kind
inline constexpr std::array<Word<rules::MoveKind>, 3> MOVE_KINDS = {{
    {"attack", rules::MoveKind::Attack},
    {"guard", rules::MoveKind::Guard},
    {"trick", rules::MoveKind::Trick},
}};

// What this text means, if it's one of the words, exactly as written
template <typename Value, std::size_t Count>
std::optional<Value> valueOf(const std::string& text,
                             const std::array<Word<Value>, Count>& words)
{
    for (const Word<Value>& word : words)
    {
        if (text == word.text)
        {
            return word.value;
        }
    }
    return std::nullopt;
}

// The word for this value, or its number if no word stands for it
template <typename Value, std::size_t Count>
std::string wordFor(Value value, const std::array<Word<Value>, Count>& words)
{
    for (const Word<Value>& word : words)
    {
        if (word.value == value)
        {
            return word.text;
        }
    }
    return std::to_string(static_cast<int>(value));
}

// The words as a rule lists them, as in "attack, guard or trick"
template <typename Value, std::size_t Count>
std::string anyOf(const std::array<Word<Value>, Count>& words)
{
    std::string text;
    for (std::size_t place = 0; place < Count; ++place)
    {
        if (place > 0)
        {
            text += place + 1 == Count ? " or " : ", ";
        }
        text += words[place].text;
    }
    return text;
}

}
