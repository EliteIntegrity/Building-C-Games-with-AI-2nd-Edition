// What a move does, in words, as Words.h's moveWords() says, from Chapter
// 28, which the Field Journal and a seen move's tip show.
#include "Words.h"
#include <cstddef>   // std::size_t, for places among the effects
#include <vector>    // std::vector, for the effects' words
#include "rules/Effect.h"
#include "rules/Enemy.h"
#include "Naming.h"

namespace words
{

namespace
{

// Whom an effect of an enemy's move lands on, as a sentence names them:
// the enemy that makes it is "itself", and the hero "you". A move has no
// chosen enemy, so its Chosen effects land on no one
std::string whom(rules::Target target)
{
    switch (target)
    {
    case rules::Target::Chosen:
        return "no one";
    case rules::Target::Self:
        return "itself";
    case rules::Target::AllEnemies:
        return "every enemy";
    case rules::Target::RandomEnemy:
        return "a random enemy";
    case rules::Target::Hero:
        return "you";
    }
    return "";
}

// An id as a name, for a card or an enemy that moveWords() can't look up,
// having no catalog: each word of it with a capital, as in "Drip Bat" for
// "drip_bat", which is how the data's ids are made from their names
std::string idName(const std::string& id)
{
    std::string name;
    bool starts = true;
    for (const char letter : id)
    {
        if (letter == '_')
        {
            name += ' ';
            starts = true;
            continue;
        }
        name += starts && letter >= 'a' && letter <= 'z'
                    ? static_cast<char>(letter - 'a' + 'A')
                    : letter;
        starts = false;
    }
    return name;
}

// The word for so many of a thing, with "s" after it for more than one
std::string many(int count, const std::string& thing)
{
    return std::to_string(count) + " " + thing + (count == 1 ? "" : "s");
}

// What an effect does, as a verb with what follows it, for "It" to start:
// such as "deals 4 damage to you" or "lowers the Light by 1"
std::string doing(const rules::Effect& effect)
{
    const std::string amount = std::to_string(effect.amount);
    const bool self = effect.target == rules::Target::Self;
    switch (effect.kind)
    {
    case rules::EffectKind::Damage:
        return "deals " + amount + " damage to " + whom(effect.target);
    case rules::EffectKind::Guard:
        return self ? "gains " + amount + " Guard"
                    : "gives " + whom(effect.target) + " " + amount +
                          " Guard";
    case rules::EffectKind::Draw:
        return "makes you draw " + many(effect.amount, "card");
    case rules::EffectKind::GainStamina:
        return "gives you " + amount + " Stamina";
    case rules::EffectKind::ChangeLight:
        return effect.amount < 0
                   ? "lowers the Light by " + std::to_string(-effect.amount)
                   : "raises the Light by " + amount;
    case rules::EffectKind::SetLight:
        return "sets the Light to " + amount;
    case rules::EffectKind::ApplyStatus:
    {
        // Shaken and Exposed count turns, as a card's words say them
        const std::string status = statusName(effect.status);
        if (effect.status == rules::Status::Shaken ||
            effect.status == rules::Status::Exposed)
        {
            return "leaves " + whom(effect.target) + " " + status +
                   " for " + many(effect.amount, "turn");
        }
        return self ? "gains " + amount + " " + status
                    : "gives " + whom(effect.target) + " " + amount + " " +
                          status;
    }
    case rules::EffectKind::AddCard:
        return "puts " + amount + " " + idName(effect.card) +
               (effect.amount == 1 ? " card" : " cards") +
               (effect.pile == rules::Pile::Hand ? " in your hand"
                                                 : " on your discard pile");
    case rules::EffectKind::Heal:
        return self ? "heals " + amount + " health"
                    : "heals " + whom(effect.target) + " by " + amount;
    case rules::EffectKind::Summon:
        return "calls " + many(effect.amount, idName(effect.enemy)) +
               " into the fight";
    }
    return "";
}

// When an effect is carried out, after what it does, as in " in the Dark",
// or "" for one that always is
std::string when(const rules::Effect& effect)
{
    const std::string light = std::to_string(effect.conditionAmount);
    switch (effect.condition)
    {
    case rules::Condition::Always:
        return "";
    case rules::Condition::InDark:
        return " in the Dark";
    case rules::Condition::NotDark:
        return " out of the Dark";
    case rules::Condition::LightAtLeast:
        return " with at least " + light + " Light";
    case rules::Condition::LightAtMost:
        return " with at most " + light + " Light";
    case rules::Condition::LightIs:
        return " at exactly " + light + " Light";
    }
    return "";
}

}

std::string moveWords(const rules::MoveDef& move)
{
    // Each effect in its order, how many times it lands where that's more
    // than once, and when it's carried out, if not always
    std::vector<std::string> parts;
    for (const rules::Effect& effect : move.effects)
    {
        std::string part = doing(effect);
        if (effect.times > 1)
        {
            part += " " + std::to_string(effect.times) + " times";
        }
        parts.push_back(part + when(effect));
    }
    if (parts.empty())
    {
        return "It does nothing.";
    }

    // One sentence, its parts listed as a sentence lists them, as in "It
    // deals 4 damage to you, and lowers the Light by 1."
    std::string text = "It " + parts.front();
    for (std::size_t place = 1; place < parts.size(); ++place)
    {
        text += place + 1 == parts.size() ? ", and " : ", ";
        text += parts[place];
    }
    return text + ".";
}

}
