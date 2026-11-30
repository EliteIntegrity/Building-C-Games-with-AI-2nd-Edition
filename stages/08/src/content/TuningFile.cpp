#include "Fields.h"
#include "Read.h"

namespace content
{

Tuning readTuning(const Parsed& file, const std::set<std::string>* cardIds,
                  std::vector<Problem>& problems)
{
    // tuning.json has no entries, so its problems name none, and the fields
    // named twice in it come first
    std::vector<std::string> notes = repeatNotes(file, 0);
    ObjectReader tuning(file.value, "", notes);
    tuning.onlyFields({"startingHealth", "startingDeck"}, "tuning.json");

    Tuning read;
    read.startingHealth =
        tuning.number("startingHealth", 1, MOST_NUMBER).value_or(0);

    // The deck names each card once for each copy. Without a list of
    // cards, its ids can't be judged
    const nlohmann::json* deck =
        tuning.list("startingDeck", "a list of card ids");
    if (deck != nullptr)
    {
        if (deck->empty())
        {
            tuning.note("\"startingDeck\" must have at least one card");
        }
        if (cardIds != nullptr)
        {
            tuning.checkNames("startingDeck", *deck, *cardIds,
                              "a card in cards.json");
        }
        for (const nlohmann::json& card : *deck)
        {
            if (card.is_string())
            {
                read.startingDeck.push_back(card.get<std::string>());
            }
        }
    }

    for (const std::string& what : notes)
    {
        problems.push_back(Problem{"tuning.json", "", what});
    }
    return read;
}

}
