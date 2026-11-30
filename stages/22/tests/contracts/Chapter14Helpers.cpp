// The helpers for Chapter 14's tests, as Chapter14Helpers.h gives them.
#include "Chapter14Helpers.h"

using namespace rules;

Catalog chapter14Catalog()
{
    Catalog catalog = chapter12Catalog();

    Effect might{EffectKind::ApplyStatus, 2, 1, Target::Self};
    might.status = Status::Might;
    CardDef buildUp;
    buildUp.id = "build_up";
    buildUp.name = "Build Up";
    buildUp.text = "Deal 3 damage, gain 2 Might, then deal 3 damage";
    buildUp.kind = CardKind::Attack;
    buildUp.effects = {Effect{EffectKind::Damage, 3, 1, Target::Chosen},
                       might,
                       Effect{EffectKind::Damage, 3, 1, Target::Chosen}};
    catalog.cards[buildUp.id] = buildUp;

    EnemyDef bramble;
    bramble.id = "bramble";
    bramble.name = "Bramble";
    bramble.health = 30;
    bramble.triggers = {Trigger{
        Moment::Hurt, {Effect{EffectKind::Damage, 2, 1, Target::Hero}}}};
    catalog.enemies[bramble.id] = bramble;

    FindDef lens;
    lens.id = "cracked_lens";
    lens.name = "Cracked Lens";
    lens.text = "In the Dark, your hits deal 3 more. Once per run, survive a "
                "killing blow with 1 health; then it breaks";
    lens.perks = {Perk{PerkKind::DarkHitsHarder, 3},
                  Perk{PerkKind::SurviveOnce, 0}};
    catalog.finds[lens.id] = lens;
    return catalog;
}

std::string byText(int by)
{
    return by == HERO ? "hero" : "@" + std::to_string(by);
}

std::string explainedText(const Event& event)
{
    std::string text = eventText(event) + " by " + byText(event.by);
    if (!event.id.empty())
    {
        text += " " + event.id;
    }
    return text + ": " + partsText(event.parts);
}

std::vector<std::string> explainedTexts(const std::vector<Event>& events)
{
    std::vector<std::string> texts;
    for (const Event& event : events)
    {
        if (event.kind == EventKind::Damaged ||
            event.kind == EventKind::GuardGained)
        {
            texts.push_back(explainedText(event));
        }
    }
    return texts;
}
