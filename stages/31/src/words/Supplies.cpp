// From Chapter 31, the supplies' words, as Words.h and docs/WORDS.md say:
// what the pack holds, what packing does, and a card packed.
#include "Words.h"
#include <cstddef>   // std::size_t, for places in the pack

namespace words
{

std::string packWords(const rules::RunView& view,
                      const rules::Catalog& catalog)
{
    const std::size_t held = view.pack.size();
    if (held == 0)
    {
        return "Your pack is empty. It holds " +
               std::to_string(rules::PACK_SIZE) + ".";
    }

    // The names in the order packed: ", " between them, and " and " before
    // the last
    std::string text = "In your pack: ";
    for (std::size_t place = 0; place < held; ++place)
    {
        if (place > 0)
        {
            text += place + 1 == held ? " and " : ", ";
        }
        text += cardName(view.pack[place], catalog);
    }
    const auto size = static_cast<std::size_t>(rules::PACK_SIZE);
    if (held >= size)
    {
        return text + ". It's full.";
    }
    return text + ". Room for " + std::to_string(size - held) + " more.";
}

std::string packingWords()
{
    return "A Used-up card can go in your pack instead: it's in your hand as "
           "every fight starts, until you play it, once.";
}

std::string packedWords(const rules::Event& event,
                        const rules::Catalog& catalog)
{
    if (event.kind != rules::EventKind::CardPacked)
    {
        return "";
    }
    return cardName(event.id, catalog) + " goes in your pack.";
}

}
