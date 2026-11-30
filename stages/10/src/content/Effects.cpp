#include <cstddef>   // std::size_t, for places and for counting notes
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

// Reads one effect of a card or, when onMove, of an enemy's move, noting
// what's wrong with it after its where, such as "effect 2: "
rules::Effect readEffect(const nlohmann::json& value, const std::string& where,
                         bool onMove, std::vector<std::string>& notes)
{
    rules::Effect made;
    ObjectReader effect(value, where, notes);
    if (!effect.isObject())
    {
        return made;
    }
    effect.onlyFields({"do", "amount", "times", "target"}, "an effect");

    // What its other fields may be depends on what it does, so with no do to
    // go by, they aren't checked, not even for being there
    const std::optional<rules::EffectKind> kind =
        effect.word("do", EFFECT_KINDS);
    if (!kind.has_value())
    {
        return made;
    }
    made.kind = *kind;
    made.amount = readAmount(effect, *kind).value_or(0);

    // Left out, times is 1
    if (effect.find("times") != nullptr)
    {
        made.times = effect.number("times", 1, MOST_NUMBER).value_or(1);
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
    return made;
}

}

bool readEffects(const nlohmann::json* list, const std::string& where,
                 bool onMove, std::vector<rules::Effect>& effects,
                 std::vector<std::string>& notes)
{
    if (list == nullptr)
    {
        return false;
    }

    // The effects are counted from 1, in the order they're carried out
    const std::size_t before = notes.size();
    for (std::size_t place = 1; place <= list->size(); ++place)
    {
        const std::string at =
            where + "effect " + std::to_string(place) + ": ";
        effects.push_back(readEffect((*list)[place - 1], at, onMove, notes));
    }
    return notes.size() == before;
}

}
