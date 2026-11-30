#include <cstddef>   // std::size_t, for places in lists and in text
#include <cstdlib>   // std::abs, for an amount without its sign
#include "Fields.h"
#include "Read.h"
#include "Words.h"

namespace content
{

namespace
{

// A number in a card's text: as it's written, and its value, which is the
// same digits with no 0s in front, so "07" is 7
struct TextNumber
{
    std::string written;
    std::string value;
};

// Whether a character is one of the digits 0 to 9
bool isDigit(char letter)
{
    return letter >= '0' && letter <= '9';
}

// The numbers in a text, which are its runs of digits, in order
std::vector<TextNumber> numbersIn(const std::string& text)
{
    std::vector<TextNumber> numbers;
    std::size_t at = 0;
    while (at < text.size())
    {
        if (!isDigit(text[at]))
        {
            ++at;
            continue;
        }
        std::size_t end = at;
        while (end < text.size() && isDigit(text[end]))
        {
            ++end;
        }
        const std::string written = text.substr(at, end - at);
        const std::size_t first = written.find_first_not_of('0');
        numbers.push_back(TextNumber{
            written, first == std::string::npos ? "0" : written.substr(first)});
        at = end;
    }
    return numbers;
}

// Checks that the numbers in a card's text match its effects, as "A Card's
// Text" in docs/DATA.md says, and notes each that doesn't
void checkText(const std::string& text,
               const std::vector<rules::Effect>& effects,
               std::vector<std::string>& notes)
{
    // Every number in the text is 1, or the amount of one of its effects
    // without its sign, or the times of one of them. Each number that isn't
    // is noted once, however often it's there
    std::set<std::string> matched = {"1"};
    for (const rules::Effect& effect : effects)
    {
        matched.insert(std::to_string(std::abs(effect.amount)));
        matched.insert(std::to_string(effect.times));
    }
    std::set<std::string> inText;
    std::set<std::string> noted;
    for (const TextNumber& number : numbersIn(text))
    {
        inText.insert(number.value);
        if (matched.count(number.value) == 0 &&
            noted.insert(number.value).second)
        {
            notes.push_back("the text has the number " + number.written +
                            ", which isn't the amount or the times of any "
                            "of its effects");
        }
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
// before it are given, so a repeat can be told, and its own is added.
// Returns the card, or nothing if anything is wrong with it
std::optional<rules::CardDef> readCard(const nlohmann::json& value,
                                       std::set<std::string>& usableIds,
                                       std::vector<std::string>& notes)
{
    if (!value.is_object())
    {
        notes.push_back("must be an object, not " + shown(value));
        return std::nullopt;
    }
    const std::size_t before = notes.size();
    ObjectReader card(value, "", notes);
    card.onlyFields({"id", "name", "kind", "rarity", "cost", "text",
                     "effects"},
                    "a card");

    rules::CardDef made;
    const std::optional<std::string> id = card.id("id");
    if (id.has_value())
    {
        if (!usableIds.insert(*id).second)
        {
            card.note("an earlier card has the same id");
        }
        made.id = *id;
    }
    made.name = card.text("name").value_or("");
    made.kind = card.word("kind", CARD_KINDS).value_or(made.kind);
    made.rarity = card.word("rarity", RARITIES).value_or(made.rarity);
    made.cost = card.number("cost", 0, MOST_NUMBER).value_or(0);
    const std::optional<std::string> text = card.text("text");
    made.text = text.value_or("");

    // The effects are counted from 1, in the order they're carried out
    const nlohmann::json* effects = card.list("effects", "a list of effects");
    bool effectsFine = effects != nullptr;
    if (effects != nullptr)
    {
        for (std::size_t place = 0; place < effects->size(); ++place)
        {
            const std::string where =
                "effect " + std::to_string(place + 1) + ": ";
            const std::optional<rules::Effect> effect =
                readEffect((*effects)[place], where, false, notes);
            if (effect.has_value())
            {
                made.effects.push_back(*effect);
            }
            effectsFine = effectsFine && effect.has_value();
        }
    }

    // A mistake in the text or an effect would make the two disagree too,
    // so they're compared only when both are otherwise fine
    if (text.has_value() && effectsFine)
    {
        checkText(*text, made.effects, notes);
    }

    if (notes.size() != before)
    {
        return std::nullopt;
    }
    return made;
}

}

std::set<std::string> readCards(const Parsed& file, rules::Catalog& catalog,
                                std::vector<Problem>& problems)
{
    std::set<std::string> usableIds;
    std::set<std::string> writtenIds;
    const nlohmann::json& cards = file.value;
    for (std::size_t place = 1; place <= cards.size(); ++place)
    {
        const nlohmann::json& value = cards[place - 1];
        const std::string* written = writtenId(value);
        if (written != nullptr)
        {
            writtenIds.insert(*written);
        }

        // The fields named twice come first, then the rest
        std::vector<std::string> notes = repeatNotes(file, place);
        const std::optional<rules::CardDef> card =
            readCard(value, usableIds, notes);
        const std::string entry = entryName(value, place);
        for (const std::string& what : notes)
        {
            problems.push_back(Problem{"cards.json", entry, what});
        }
        if (card.has_value())
        {
            catalog.cards[card->id] = *card;
        }
    }
    return writtenIds;
}

}
