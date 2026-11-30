// checkText(), which checks that the numbers in a card's or a find's text
// match its effects, its triggers' effects and its perks, as "A Card's or a
// Find's Text" in docs/DATA.md says, and from Chapter 16 checkOptionText(),
// which checks an option's text against its outcomes' amounts in the same
// way, as "An Option's Text" says
#include <cstddef>   // std::size_t, for places in lists and in text
#include <cstdlib>   // std::abs, for an amount without its sign
#include <set>       // std::set, for the numbers matched and in the text
#include <utility>   // std::pair, for a number and how it's written
#include "Read.h"

namespace content
{

namespace
{

// The numbers in a text, which are its runs of digits, each once, in the
// order they're first written: each one's value, its digits with no 0s in
// front, so "07" is 7, and how it's first written
std::vector<std::pair<std::string, std::string>> numbersIn(
    const std::string& text)
{
    const char* digits = "0123456789";
    std::vector<std::pair<std::string, std::string>> numbers;
    std::set<std::string> seen;
    std::size_t at = text.find_first_of(digits);
    while (at != std::string::npos)
    {
        const std::size_t end = text.find_first_not_of(digits, at);
        const std::string written = text.substr(at, end - at);
        const std::size_t first = written.find_first_not_of('0');
        const std::string number =
            first == std::string::npos ? "0" : written.substr(first);
        if (seen.insert(number).second)
        {
            numbers.emplace_back(number, written);
        }
        at = text.find_first_of(digits, end);
    }
    return numbers;
}

// Whether an effect's condition goes by an amount of Light, which is then
// one of its numbers
bool hasConditionAmount(const rules::Effect& effect)
{
    return effect.condition == rules::Condition::LightAtLeast ||
           effect.condition == rules::Condition::LightAtMost ||
           effect.condition == rules::Condition::LightIs;
}

// Whether a perk has an amount, which is then one of its numbers
bool hasPerkAmount(const rules::Perk& perk)
{
    return perk.kind == rules::PerkKind::DarkHitsHarder ||
           perk.kind == rules::PerkKind::MapSight;
}

// Adds the numbers of these effects to those a text may have: each one's
// amount without its sign, its times, and any amount its condition has
void addNumbers(const std::vector<rules::Effect>& effects,
                std::set<std::string>& matched)
{
    for (const rules::Effect& effect : effects)
    {
        matched.insert(std::to_string(std::abs(effect.amount)));
        matched.insert(std::to_string(effect.times));
        if (hasConditionAmount(effect))
        {
            matched.insert(std::to_string(effect.conditionAmount));
        }
    }
}

// Notes each amount of these effects, and each amount of their conditions,
// that isn't in the text, unless it's 1, which a text often says in words,
// as in "draw a card". Where is said before each, as in "trigger 1, "
void checkAmounts(const std::vector<rules::Effect>& effects,
                  const std::string& where,
                  const std::set<std::string>& inText,
                  std::vector<std::string>& notes)
{
    for (std::size_t place = 0; place < effects.size(); ++place)
    {
        const rules::Effect& effect = effects[place];
        const std::string at =
            where + "effect " + std::to_string(place + 1) + ": ";
        const std::string amount = std::to_string(std::abs(effect.amount));
        if (amount != "1" && inText.count(amount) == 0)
        {
            notes.push_back(at + "its amount, " + amount +
                            ", isn't in the text");
        }
        const std::string light = std::to_string(effect.conditionAmount);
        if (hasConditionAmount(effect) && light != "1" &&
            inText.count(light) == 0)
        {
            notes.push_back(at + "its conditionAmount, " + light +
                            ", isn't in the text");
        }
    }
}

}

void checkText(const std::string& text,
               const std::vector<rules::Effect>& effects,
               const std::vector<rules::Trigger>& triggers,
               const std::vector<rules::Perk>& perks,
               std::vector<std::string>& notes)
{
    // Every number in the text is 1, or one of the entry's numbers
    std::set<std::string> matched = {"1"};
    addNumbers(effects, matched);
    for (const rules::Trigger& trigger : triggers)
    {
        addNumbers(trigger.effects, matched);
    }
    for (const rules::Perk& perk : perks)
    {
        if (hasPerkAmount(perk))
        {
            matched.insert(std::to_string(perk.amount));
        }
    }

    // Each number that matches nothing is noted once, as it's first
    // written, however often it's there
    std::set<std::string> inText;
    for (const auto& [number, written] : numbersIn(text))
    {
        inText.insert(number);
        if (matched.count(number) == 0)
        {
            notes.push_back("the text has the number " + written +
                            ", which isn't the amount or the times of any "
                            "of its effects");
        }
    }

    // Each amount, each condition's amount and each perk's amount is in the
    // text, unless it's 1. Times needn't be
    checkAmounts(effects, "", inText, notes);
    for (std::size_t place = 0; place < triggers.size(); ++place)
    {
        checkAmounts(triggers[place].effects,
                     "trigger " + std::to_string(place + 1) + ", ", inText,
                     notes);
    }
    for (std::size_t place = 0; place < perks.size(); ++place)
    {
        const std::string amount = std::to_string(perks[place].amount);
        if (hasPerkAmount(perks[place]) && amount != "1" &&
            inText.count(amount) == 0)
        {
            notes.push_back("perk " + std::to_string(place + 1) +
                            ": its amount, " + amount +
                            ", isn't in the text");
        }
    }
}

void checkOptionText(const std::string& text,
                     const std::vector<rules::Outcome>& outcomes,
                     std::size_t place, std::vector<std::string>& notes)
{
    // Every number in the text is 1, or one of its outcomes' amounts. An
    // outcome with no amount adds none
    const std::string where = "option " + std::to_string(place);
    std::set<std::string> matched = {"1"};
    for (const rules::Outcome& outcome : outcomes)
    {
        if (outcomeHasAmount(outcome.kind))
        {
            matched.insert(std::to_string(outcome.amount));
        }
    }
    std::set<std::string> inText;
    for (const auto& [number, written] : numbersIn(text))
    {
        inText.insert(number);
        if (matched.count(number) == 0)
        {
            notes.push_back(where + ": the text has the number " + written +
                            ", which isn't the amount of any of its "
                            "outcomes");
        }
    }

    // and each amount is in the text, unless it's 1, which a text often
    // says in words, as in "trim the lamp once more"
    for (std::size_t at = 0; at < outcomes.size(); ++at)
    {
        const std::string amount = std::to_string(outcomes[at].amount);
        if (outcomeHasAmount(outcomes[at].kind) && amount != "1" &&
            inText.count(amount) == 0)
        {
            notes.push_back(where + ", outcome " + std::to_string(at + 1) +
                            ": its amount, " + amount +
                            ", isn't in the text");
        }
    }
}

}
