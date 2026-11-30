// The words part's own names, as Naming.h says.
#include "Naming.h"
#include "rules/Enemy.h"

namespace words
{

std::string moveName(const rules::Catalog& catalog, const std::string& enemy,
                     const std::string& move)
{
    const rules::EnemyDef* def = catalog.findEnemy(enemy);
    const rules::MoveDef* found =
        def != nullptr ? def->findMove(move) : nullptr;
    return found != nullptr ? found->name : "";
}

std::string thingName(const std::string& id, const rules::FightView& view,
                      const rules::Catalog& catalog)
{
    const rules::FindDef* find = catalog.findFind(id);
    for (const rules::Find& had : view.finds)
    {
        if (had.id == id && find != nullptr)
        {
            return find->name;
        }
    }
    const rules::CardDef* card = catalog.findCard(id);
    if (card != nullptr)
    {
        return card->name;
    }
    return find != nullptr ? find->name : id;
}

std::string capitalized(std::string text)
{
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
    {
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    }
    return text;
}

std::string statusName(rules::Status status)
{
    switch (status)
    {
    case rules::Status::Might:
        return "Might";
    case rules::Status::Footing:
        return "Footing";
    case rules::Status::Bleed:
        return "Bleed";
    case rules::Status::Shaken:
        return "Shaken";
    case rules::Status::Exposed:
        return "Exposed";
    }
    return "";
}

}
