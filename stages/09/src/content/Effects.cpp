#include <cstddef>   // std::size_t, for counting notes
#include "Fields.h"
#include "Read.h"
#include "Words.h"

namespace content
{

namespace
{

// Whether an effect of this kind is aimed at someone, and so has a target
bool isAimed(rules::EffectKind kind)
{
    return kind == rules::EffectKind::Damage ||
           kind == rules::EffectKind::Guard;
}

// The effect's amount, which has its own range for each kind of effect, or
// nothing after noting why not
std::optional<int> readAmount(ObjectReader& effect, rules::EffectKind kind)
{
    switch (kind)
    {
    case rules::EffectKind::Damage:
    case rules::EffectKind::Guard:
        // Might and Footing, from Chapter 11, can add to 0
        return effect.number("amount", 0, MOST_NUMBER);
    case rules::EffectKind::Draw:
    case rules::EffectKind::GainStamina:
        return effect.number("amount", 1, MOST_NUMBER);
    case rules::EffectKind::SetLight:
        return effect.number("amount", 0, rules::MAX_LIGHT);
    case rules::EffectKind::ChangeLight:
        break;
    }

    // The Light goes up or down, but a change of 0 could never do anything
    const nlohmann::json* value = effect.need("amount");
    if (value == nullptr)
    {
        return std::nullopt;
    }
    const std::optional<int> amount =
        wholeNumber(*value, -rules::MAX_LIGHT, rules::MAX_LIGHT);
    if (!amount.has_value() || *amount == 0)
    {
        effect.wrong("amount",
                     numberRule(1, rules::MAX_LIGHT) + " or from -" +
                         std::to_string(rules::MAX_LIGHT) + " to -1",
                     *value);
        return std::nullopt;
    }
    return amount;
}

}

std::optional<rules::Effect> readEffect(const nlohmann::json& value,
                                        const std::string& where, bool onMove,
                                        std::vector<std::string>& notes)
{
    if (!value.is_object())
    {
        notes.push_back(where + "must be an object, not " + shown(value));
        return std::nullopt;
    }
    const std::size_t before = notes.size();
    ObjectReader effect(value, where, notes);
    effect.onlyFields({"do", "amount", "times", "target"}, "an effect");

    // What its other fields may be depends on what it does, so with no do to
    // go by, they aren't checked, not even for being there
    const std::optional<rules::EffectKind> kind =
        effect.word("do", EFFECT_KINDS);
    if (!kind.has_value())
    {
        return std::nullopt;
    }

    rules::Effect made;
    made.kind = *kind;
    made.amount = readAmount(effect, *kind).value_or(0);

    // Left out, times is 1
    const nlohmann::json* times = effect.find("times");
    if (times != nullptr)
    {
        const std::optional<int> count = wholeNumber(*times, 1, MOST_NUMBER);
        if (count.has_value())
        {
            made.times = *count;
        }
        else
        {
            effect.wrong("times", numberRule(1, MOST_NUMBER), *times);
        }
    }

    // A move has no chosen enemy, so its effects can't be aimed at one. An
    // effect that isn't aimed at anyone is aimed at self, as Effect.h asks,
    // so a card with only those needs no enemy to be played at
    if (isAimed(*kind))
    {
        const std::optional<rules::Target> target =
            onMove ? effect.word("target", MOVE_TARGETS)
                   : effect.word("target", CARD_TARGETS);
        made.target = target.value_or(rules::Target::Self);
    }
    else
    {
        if (effect.find("target") != nullptr)
        {
            effect.note("\"target\" isn't a field of a " +
                        wordFor(*kind, EFFECT_KINDS) + " effect");
        }
        made.target = rules::Target::Self;
    }

    if (notes.size() != before)
    {
        return std::nullopt;
    }
    return made;
}

}
