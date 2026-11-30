// Finding a picture in the list by its name, and which picture a card, an
// enemy and a fight's cave show, as Pictures.h says.
#include "Pictures.h"
#include "rules/Catalog.h"
#include "rules/Map.h"

// What Pictures.h declares: finding a picture in the list by its name, and
// which picture a card, an enemy and a fight's cave show
namespace screen
{

const Picture* findPicture(std::string_view name)
{
    for (const Picture& picture : PICTURES)
    {
        if (picture.name == name)
        {
            return &picture;
        }
    }
    return nullptr;
}

std::string cardPicture(const rules::Catalog& catalog,
                        const std::string& cardId)
{
    // A mended card shows the picture of the first card, by id, that names
    // it as its mended form. The catalog's cards are in order of their ids
    const rules::CardDef* card = catalog.findCard(cardId);
    if (card != nullptr && card->rarity == rules::Rarity::Mended)
    {
        for (const auto& [id, other] : catalog.cards)
        {
            if (other.mended == cardId)
            {
                return "cards/" + id;
            }
        }
    }
    return "cards/" + cardId;
}

std::string enemyPicture(const std::string& enemyId)
{
    return "enemies/" + enemyId;
}

std::string cavePicture(rules::Zone zone, bool boss)
{
    if (boss)
    {
        return "caves/boss";
    }
    switch (zone)
    {
    case rules::Zone::Upper:
        return "caves/upper";
    case rules::Zone::Flooded:
        return "caves/middle";
    case rules::Zone::Deep:
        break;
    }
    return "caves/deep";
}

}
