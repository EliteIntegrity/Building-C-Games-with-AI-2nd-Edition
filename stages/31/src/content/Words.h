// The fixed words the data files' fields may take, as docs/DATA.md gives
// them, and what each means to the rules.
#pragma once
#include <array>     // std::array, for each field's words
#include <cstddef>   // std::size_t, for how many words a field has
#include <optional>  // std::optional, for text that's none of the words
#include <string>    // std::string, for the words and the rules made of them
#include "rules/Card.h"
#include "rules/Effect.h"
#include "rules/Enemy.h"
#include "rules/Map.h"
#include "rules/Outcome.h"
#include "rules/Perk.h"
#include "rules/Status.h"
#include "rules/Trigger.h"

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

// The words for a card's kind
inline constexpr std::array<Word<rules::CardKind>, 3> CARD_KINDS = {{
    {"attack", rules::CardKind::Attack},
    {"skill", rules::CardKind::Skill},
    {"gear", rules::CardKind::Gear},
}};

// The words for a card's rarity. A mended card, from Chapter 16, is another
// card's mended form
inline constexpr std::array<Word<rules::Rarity>, 5> RARITIES = {{
    {"starter", rules::Rarity::Starter},
    {"common", rules::Rarity::Common},
    {"uncommon", rules::Rarity::Uncommon},
    {"rare", rules::Rarity::Rare},
    {"mended", rules::Rarity::Mended},
}};

// The words for what an effect does: its do
inline constexpr std::array<Word<rules::EffectKind>, 10> EFFECT_KINDS = {{
    {"damage", rules::EffectKind::Damage},
    {"guard", rules::EffectKind::Guard},
    {"draw", rules::EffectKind::Draw},
    {"gain_stamina", rules::EffectKind::GainStamina},
    {"change_light", rules::EffectKind::ChangeLight},
    {"set_light", rules::EffectKind::SetLight},
    {"apply_status", rules::EffectKind::ApplyStatus},
    {"add_card", rules::EffectKind::AddCard},
    {"heal", rules::EffectKind::Heal},
    {"summon", rules::EffectKind::Summon},
}};

// The words for the status an apply_status effect gives
inline constexpr std::array<Word<rules::Status>, 5> STATUSES = {{
    {"might", rules::Status::Might},
    {"footing", rules::Status::Footing},
    {"bleed", rules::Status::Bleed},
    {"shaken", rules::Status::Shaken},
    {"exposed", rules::Status::Exposed},
}};

// The words for the pile an add_card effect's cards go to
inline constexpr std::array<Word<rules::Pile>, 2> PILES = {{
    {"hand", rules::Pile::Hand},
    {"discard_pile", rules::Pile::DiscardPile},
}};

// The words for an effect's condition
inline constexpr std::array<Word<rules::Condition>, 6> CONDITIONS = {{
    {"always", rules::Condition::Always},
    {"in_dark", rules::Condition::InDark},
    {"not_dark", rules::Condition::NotDark},
    {"light_at_least", rules::Condition::LightAtLeast},
    {"light_at_most", rules::Condition::LightAtMost},
    {"light_is", rules::Condition::LightIs},
}};

// The words for a trigger's moment. PlaceEntered isn't one yet: from
// Chapter 16 a run wakes it, but no find in the data has one yet, so the
// format waits to take the word, as docs/DATA.md says
inline constexpr std::array<Word<rules::Moment>, 9> MOMENTS = {{
    {"fight_start", rules::Moment::FightStart},
    {"turn_start", rules::Moment::TurnStart},
    {"turn_end", rules::Moment::TurnEnd},
    {"card_played", rules::Moment::CardPlayed},
    {"light_changed", rules::Moment::LightChanged},
    {"hurt", rules::Moment::Hurt},
    {"enemy_died", rules::Moment::EnemyDied},
    {"fight_end", rules::Moment::FightEnd},
    {"light_fell", rules::Moment::LightFell},
}};

// The words for a find's perk: all five of the rules'
inline constexpr std::array<Word<rules::PerkKind>, 5> FIND_PERKS = {{
    {"ignore_dark_damage", rules::PerkKind::IgnoreDarkDamage},
    {"dark_hits_harder", rules::PerkKind::DarkHitsHarder},
    {"see_intentions_in_dim", rules::PerkKind::SeeIntentionsInDim},
    {"map_sight", rules::PerkKind::MapSight},
    {"survive_once", rules::PerkKind::SurviveOnce},
}};

// The words for a gear card's perk: the first three of a find's, since Gear
// can't break, and is gone before the map
inline constexpr std::array<Word<rules::PerkKind>, 3> CARD_PERKS = {{
    {"ignore_dark_damage", rules::PerkKind::IgnoreDarkDamage},
    {"dark_hits_harder", rules::PerkKind::DarkHitsHarder},
    {"see_intentions_in_dim", rules::PerkKind::SeeIntentionsInDim},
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

// The words for what must hold for an enemy's rule to act: its when
inline constexpr std::array<Word<rules::When>, 3> WHENS = {{
    {"health_below_half", rules::When::HealthBelowHalf},
    {"alone", rules::When::Alone},
    {"in_dark", rules::When::InDark},
}};

// From Chapter 16: the words for an encounter's zone
inline constexpr std::array<Word<rules::Zone>, 3> ZONES = {{
    {"upper", rules::Zone::Upper},
    {"flooded", rules::Zone::Flooded},
    {"deep", rules::Zone::Deep},
}};

// From Chapter 16: the words for an encounter's kind: the kinds of place a
// fight is at
inline constexpr std::array<Word<rules::PlaceKind>, 3> ENCOUNTER_KINDS = {{
    {"fight", rules::PlaceKind::Fight},
    {"hard_fight", rules::PlaceKind::HardFight},
    {"boss", rules::PlaceKind::Boss},
}};

// From Chapter 16: the words for what an outcome does: its do
inline constexpr std::array<Word<rules::OutcomeKind>, 10> OUTCOME_KINDS = {{
    {"heal", rules::OutcomeKind::Heal},
    {"lose_health", rules::OutcomeKind::LoseHealth},
    {"gain_silver", rules::OutcomeKind::GainSilver},
    {"pay_silver", rules::OutcomeKind::PaySilver},
    {"gain_find", rules::OutcomeKind::GainFind},
    {"add_card", rules::OutcomeKind::AddCard},
    {"pick_card", rules::OutcomeKind::PickCard},
    {"leave_card", rules::OutcomeKind::LeaveCard},
    {"mend_card", rules::OutcomeKind::MendCard},
    {"trim_lamp", rules::OutcomeKind::TrimLamp},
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
