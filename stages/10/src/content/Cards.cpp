#include <cstddef>   // std::size_t, for places in lists and in text
#include <cstdlib>   // std::abs, for an amount without its sign
#include "Fields.h"
#include "Read.h"
#include "Words.h"

namespace content
{

namespace
{

// Checks that the numbers in a card's text match its effects, as "A Card's
// Text" in docs/DATA.md says, and notes each that doesn't
void checkText(const std::string& text,
               const std::vector<rules::Effect>& effects,
               std::vector<std::string>& notes)
{
    // Every number in the text is 1, or the amount of one of its effects
    // without its sign, or the times of one of them
    std::set<std::string> matched = {"1"};
    for (const rules::Effect& effect : effects)
    {
        matched.insert(std::to_string(std::abs(effect.amount)));
        matched.insert(std::to_string(effect.times));
    }

    // The numbers in the text are its runs of digits, and a number's value
    // is its digits with no 0s in front, so "07" is 7. Each number that
    // matches nothing is noted once, as it's first written, however often
    // it's there
    const char* digits = "0123456789";
    std::set<std::string> inText;
    std::size_t at = text.find_first_of(digits);
    while (at != std::string::npos)
    {
        const std::size_t end = text.find_first_not_of(digits, at);
        const std::string written = text.substr(at, end - at);
        const std::size_t first = written.find_first_not_of('0');
        const std::string number =
            first == std::string::npos ? "0" : written.substr(first);
        if (inText.insert(number).second && matched.count(number) == 0)
        {
            notes.push_back("the text has the number " + written +
                            ", which isn't the amount or the times of any "
                            "of its effects");
        }
        at = text.find_first_of(digits, end);
    }

    // Each effect's amount, without its sign, is in the text, unless it's 1,
    // which a text often says in words, as in "draw a card"
    for (std::size_t place = 0; place < effects.size(); ++place)
    {
        const std::string amount =
            std::to_string(std::abs(effects[place].amount));
        if (amount != "1" && inText.count(amount) == 0)
        {
            notes.push_back("effect " + std::to_string(place + 1) +
                            ": its amount, " + amount + ", isn't in the text");
        }
    }
}

// Reads one card, noting what's wrong with it. The usable ids of the cards
// before it are given, so a repeat can be told, and its own is added
rules::CardDef readCard(const nlohmann::json& value,
                        std::set<std::string>& usableIds,
                        std::vector<std::string>& notes)
{
    rules::CardDef made;
    ObjectReader card(value, "", notes);
    if (!card.isObject())
    {
        return made;
    }
    card.onlyFields({"id", "name", "kind", "rarity", "cost", "text",
                     "effects"},
                    "a card");
    made.id = card.id(usableIds, "an earlier card has the same id");
    made.name = card.text("name").value_or("");
    made.kind = card.word("kind", CARD_KINDS).value_or(made.kind);
    made.rarity = card.word("rarity", RARITIES).value_or(made.rarity);
    made.cost = card.number("cost", 0, MOST_NUMBER).value_or(0);
    const std::optional<std::string> text = card.text("text");
    made.text = text.value_or("");
    const bool effectsFine =
        readEffects(card.list("effects", "a list of effects"), "", false,
                    made.effects, notes);

    // A mistake in the text or an effect would make the two disagree too,
    // so they're compared only when both are otherwise fine
    if (text.has_value() && effectsFine)
    {
        checkText(*text, made.effects, notes);
    }
    return made;
}

}

void readCards(const Parsed& file, rules::Catalog& catalog,
               std::vector<Problem>& problems)
{
    std::set<std::string> usableIds;
    for (std::size_t place = 1; place <= file.value.size(); ++place)
    {
        std::vector<std::string> notes;
        const rules::CardDef card =
            readCard(file.value[place - 1], usableIds, notes);
        catalog.cards[card.id] = card;
        addProblems(file, "cards.json", place, notes, problems);
    }
}

}
