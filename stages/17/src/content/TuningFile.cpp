#include "Fields.h"
#include "Read.h"

namespace content
{

Tuning readTuning(const Parsed& file, const std::set<std::string>* cardIds,
                  std::vector<Problem>& problems)
{
    std::vector<std::string> notes;
    ObjectReader tuning(file.value, "", notes);
    tuning.onlyFields({"startingHealth", "startingDeck"}, "tuning.json");

    Tuning read;
    read.startingHealth =
        tuning.number("startingHealth", 1, MOST_NUMBER).value_or(0);

    // The deck names each card once for each copy. Without a list of
    // cards, its ids can't be judged
    const nlohmann::json* deck =
        tuning.list("startingDeck", "a list of card ids",
                    "\"startingDeck\" must have at least one card");
    if (deck != nullptr)
    {
        read.startingDeck = tuning.ids("startingDeck", *deck, cardIds,
                                       "a card in cards.json");
    }

    // tuning.json has no entries, so its problems name none
    addProblems(file, "tuning.json", 0, notes, problems);
    return read;
}

}
