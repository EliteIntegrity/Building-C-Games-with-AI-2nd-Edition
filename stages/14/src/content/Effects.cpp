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
           kind == rules::EffectKind::Guard ||
           kind == rules::EffectKind::ApplyStatus ||
           kind == rules::EffectKind::Heal;
}

// Whether an effect's condition goes by an amount of Light
bool hasAmount(rules::Condition condition)
{
    return condition == rules::Condition::LightAtLeast ||
           condition == rules::Condition::LightAtMost ||
           condition == rules::Condition::LightIs;
}

// The effect's amount, which has its own range for each kind of effect, or
// nothing after noting why not
std::optional<int> readAmount(ObjectReader& effect, rules::EffectKind kind)
{
    switch (kind)
    {
    case rules::EffectKind::Damage:
    case rules::EffectKind::Guard:
        // Might and Footing can add to 0
        return effect.number("amount", 0, MOST_NUMBER);
    case rules::EffectKind::Draw:
    case rules::EffectKind::GainStamina:
    case rules::EffectKind::ApplyStatus:
    case rules::EffectKind::AddCard:
    case rules::EffectKind::Heal:
        return effect.number("amount", 1, MOST_NUMBER);
    case rules::EffectKind::SetLight:
        return effect.number("amount", 0, rules::MAX_LIGHT);
    case rules::EffectKind::Summon:
        // A call for more than can ever be alive at once could never be met
        return effect.number("amount", 1, rules::MOST_ENEMIES);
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

// Notes that a field the effect has isn't one of its kind's, as in
// "status" isn't a field of a guard effect
void notOf(ObjectReader& effect, const char* field, rules::EffectKind kind)
{
    if (effect.find(field) != nullptr)
    {
        effect.note("\"" + std::string(field) + "\" isn't a field of " +
                    aOrAn(wordFor(kind, EFFECT_KINDS)) + " effect");
    }
}

// Reads the id in a field that names a card or an enemy, such as an
// add_card effect's card: the id of one written in its file, which is
// judged only when known has them. Rule says what it must be, as in "the
// id of a card in cards.json"
std::string readNamedId(ObjectReader& effect, const char* field,
                        const std::set<std::string>* known,
                        const std::string& rule)
{
    const nlohmann::json* value = effect.need(field);
    if (value == nullptr)
    {
        return "";
    }
    const std::string id = value->is_string() ? value->get<std::string>() : "";
    if (known != nullptr && (!value->is_string() || known->count(id) == 0))
    {
        effect.wrong(field, rule, *value);
    }
    return id;
}

// Reads what's needed for its kind: a status, a card and its pile, or the
// enemy it calls. The fields of the other kinds are noted if they're there
void readKindFields(ObjectReader& effect, rules::EffectKind kind,
                    const KnownIds& known, rules::Effect& made)
{
    if (kind == rules::EffectKind::ApplyStatus)
    {
        made.status = effect.word("status", STATUSES).value_or(made.status);
    }
    else
    {
        notOf(effect, "status", kind);
    }

    if (kind == rules::EffectKind::AddCard)
    {
        made.card = readNamedId(effect, "card", known.cards,
                                "the id of a card in cards.json");
        made.pile = effect.word("pile", PILES).value_or(made.pile);
    }
    else
    {
        notOf(effect, "card", kind);
        notOf(effect, "pile", kind);
    }

    // An enemy may call more of itself, so its own id counts
    if (kind == rules::EffectKind::Summon)
    {
        made.enemy = readNamedId(effect, "enemy", known.enemies,
                                 "the id of an enemy in enemies.json");
    }
    else
    {
        notOf(effect, "enemy", kind);
    }
}

// Reads the effect's condition, if it has one, and its amount of Light for
// a condition that goes by one. When the condition isn't one of its words,
// its amount isn't judged
void readCondition(ObjectReader& effect, rules::Effect& made)
{
    if (effect.find("condition") != nullptr)
    {
        const std::optional<rules::Condition> condition =
            effect.word("condition", CONDITIONS);
        if (!condition.has_value())
        {
            return;
        }
        made.condition = *condition;
    }

    if (hasAmount(made.condition))
    {
        made.conditionAmount =
            effect.number("conditionAmount", 0, rules::MAX_LIGHT).value_or(0);
    }
    else if (effect.find("conditionAmount") != nullptr)
    {
        effect.note("\"conditionAmount\" isn't a field of an effect whose "
                    "condition is " +
                    wordFor(made.condition, CONDITIONS));
    }
}

// Reads one effect, noting what's wrong with it after its where, such as
// "effect 2: ". Only a card's effects may be aimed at the chosen enemy
rules::Effect readEffect(const nlohmann::json& value, const std::string& where,
                         bool onCard, const KnownIds& known,
                         std::vector<std::string>& notes)
{
    rules::Effect made;
    ObjectReader effect(value, where, notes);
    if (!effect.isObject())
    {
        return made;
    }
    effect.onlyFields({"do", "amount", "times", "target", "status", "card",
                       "pile", "enemy", "condition", "conditionAmount"},
                      "an effect");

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

    // A move or a trigger has no chosen enemy, so its effects can't be
    // aimed at one. An effect that isn't aimed at anyone is aimed at self,
    // as Effect.h asks, so a card with only those needs no enemy
    if (isAimed(*kind))
    {
        const std::optional<rules::Target> target =
            onCard ? effect.word("target", CARD_TARGETS)
                   : effect.word("target", MOVE_TARGETS);
        made.target = target.value_or(rules::Target::Self);
    }
    else
    {
        notOf(effect, "target", *kind);
        made.target = rules::Target::Self;
    }

    readKindFields(effect, *kind, known, made);
    readCondition(effect, made);
    return made;
}

}

bool readEffects(const nlohmann::json* list, const std::string& where,
                 bool onCard, const KnownIds& known,
                 std::vector<rules::Effect>& effects,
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
        effects.push_back(
            readEffect((*list)[place - 1], at, onCard, known, notes));
    }
    return notes.size() == before;
}

}
