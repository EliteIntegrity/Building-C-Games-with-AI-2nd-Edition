// How the bot counts, as Count.h says.
#include "Count.h"
#include <algorithm>   // std::max, for a hit that's never below 0
#include <cstddef>     // std::size_t, for places in lists
#include "rules/Status.h"

namespace bot
{

namespace
{

// How many enemies are living
int livingCount(const rules::FightView& view)
{
    int count = 0;
    for (const rules::EnemyView& enemy : view.enemies)
    {
        count += living(enemy) ? 1 : 0;
    }
    return count;
}

// Whether an effect of a card played with this target reaches the enemy at
// this place: aimed at the Chosen enemy, played at that one; at every
// enemy; or at a random one, when that one is the only one alive
bool reaches(const rules::Effect& effect, int target, int enemy,
             const rules::FightView& view)
{
    switch (effect.target)
    {
    case rules::Target::Chosen:
        return target == enemy;
    case rules::Target::AllEnemies:
        return true;
    case rules::Target::RandomEnemy:
        return livingCount(view) == 1;
    case rules::Target::Self:
    case rules::Target::Hero:
        return false;
    }
    return false;
}

// Whether an effect is aimed at the hero, for a card: at Self or the Hero
bool atHero(const rules::Effect& effect)
{
    return effect.target == rules::Target::Self ||
           effect.target == rules::Target::Hero;
}

// The enemy at this place, which must be there
const rules::EnemyView& enemyAt(const rules::FightView& view, int enemy)
{
    return view.enemies[static_cast<std::size_t>(enemy)];
}

}

bool holds(const rules::Effect& effect, int light)
{
    switch (effect.condition)
    {
    case rules::Condition::Always:
        return true;
    case rules::Condition::InDark:
        return light == 0;
    case rules::Condition::NotDark:
        return light > 0;
    case rules::Condition::LightAtLeast:
        return light >= effect.conditionAmount;
    case rules::Condition::LightAtMost:
        return light <= effect.conditionAmount;
    case rules::Condition::LightIs:
        return light == effect.conditionAmount;
    }
    return false;
}

bool living(const rules::EnemyView& enemy)
{
    return enemy.health > 0;
}

int nearestDeath(const rules::FightView& view)
{
    int nearest = NO_ENEMY;
    int least = 0;
    for (std::size_t place = 0; place < view.enemies.size(); ++place)
    {
        const rules::EnemyView& enemy = view.enemies[place];
        const int left = enemy.health + enemy.guard;
        if (living(enemy) && (nearest == NO_ENEMY || left < least))
        {
            nearest = static_cast<int>(place);
            least = left;
        }
    }
    return nearest;
}

int hitOn(const rules::CardDef& card, int target, int enemy,
          const rules::FightView& view)
{
    const rules::StatusPoints& hero = view.statuses;
    const rules::StatusPoints& foe = enemyAt(view, enemy).statuses;
    const int more = hero.might -
                     (hero.shaken > 0 ? rules::SHAKEN_LESS : 0) +
                     (foe.exposed > 0 ? rules::EXPOSED_MORE : 0);
    int hit = 0;
    for (const rules::Effect& effect : card.effects)
    {
        if (effect.kind == rules::EffectKind::Damage &&
            holds(effect, view.light) && reaches(effect, target, enemy, view))
        {
            hit += std::max(0, effect.amount + more) * effect.times;
        }
    }
    return hit;
}

int harmOn(const rules::CardDef& card, int target, int enemy,
           const rules::FightView& view)
{
    int bleed = 0;
    for (const rules::Effect& effect : card.effects)
    {
        if (effect.kind == rules::EffectKind::ApplyStatus &&
            effect.status == rules::Status::Bleed &&
            holds(effect, view.light) && reaches(effect, target, enemy, view))
        {
            bleed += effect.amount * effect.times;
        }
    }
    return hitOn(card, target, enemy, view) + bleed;
}

int fightGuard(const rules::CardDef& card, const rules::FightView& view)
{
    int guard = 0;
    for (const rules::Effect& effect : card.effects)
    {
        if (effect.kind == rules::EffectKind::Guard &&
            holds(effect, view.light) && atHero(effect))
        {
            guard += (effect.amount + view.statuses.footing) * effect.times;
        }
    }
    return guard;
}

int runGuard(const rules::CardDef& card, int lamp)
{
    int guard = 0;
    for (const rules::Effect& effect : card.effects)
    {
        if (effect.kind == rules::EffectKind::Guard && holds(effect, lamp) &&
            atHero(effect))
        {
            guard += effect.amount * effect.times;
        }
    }
    return guard;
}

int runDamage(const rules::CardDef& card, int lamp)
{
    int damage = 0;
    for (const rules::Effect& effect : card.effects)
    {
        if (effect.kind == rules::EffectKind::Damage && holds(effect, lamp))
        {
            damage += effect.amount * effect.times;
        }
    }
    return damage;
}

int lightAfter(const rules::CardDef& card, int light)
{
    int after = light;
    for (const rules::Effect& effect : card.effects)
    {
        if (!holds(effect, light))
        {
            continue;
        }
        if (effect.kind == rules::EffectKind::ChangeLight)
        {
            after += effect.amount;
        }
        else if (effect.kind == rules::EffectKind::SetLight)
        {
            after = effect.amount;
        }
    }
    return after;
}

bool raisesLight(const rules::CardDef& card, int light)
{
    return lightAfter(card, light) > light;
}

bool lowersLight(const rules::CardDef& card, int light)
{
    return lightAfter(card, light) < light;
}

bool putsLampOut(const rules::CardDef& card, int light)
{
    for (const rules::Effect& effect : card.effects)
    {
        if (holds(effect, light) &&
            (effect.kind == rules::EffectKind::ChangeLight ||
             effect.kind == rules::EffectKind::SetLight))
        {
            return lightAfter(card, light) <= 0;
        }
    }
    return false;
}

bool strongerInDark(const rules::CardDef& card)
{
    for (const rules::Effect& effect : card.effects)
    {
        if (effect.condition == rules::Condition::InDark)
        {
            return true;
        }
    }
    return false;
}

bool draws(const rules::CardDef& card, int light)
{
    for (const rules::Effect& effect : card.effects)
    {
        if (effect.kind == rules::EffectKind::Draw && holds(effect, light) &&
            effect.amount > 0)
        {
            return true;
        }
    }
    return false;
}

bool cardToDraw(const rules::FightView& view, const rules::Catalog& catalog)
{
    if (!view.drawPile.empty())
    {
        return true;
    }
    for (const rules::Card& held : view.discardPile)
    {
        const rules::CardDef* card = catalog.findCard(held.id);
        if (card != nullptr && !draws(*card, view.light))
        {
            return true;
        }
    }
    return false;
}

bool actsAsTurnStarts(const rules::CardDef& card)
{
    if (card.kind != rules::CardKind::Gear)
    {
        return false;
    }
    for (const rules::Trigger& trigger : card.triggers)
    {
        if (trigger.moment == rules::Moment::TurnStart)
        {
            return true;
        }
    }
    return false;
}

int rareness(const rules::CardDef& card)
{
    switch (card.rarity)
    {
    case rules::Rarity::Common:
        return 1;
    case rules::Rarity::Uncommon:
        return 2;
    case rules::Rarity::Rare:
        return 3;
    case rules::Rarity::Starter:
    case rules::Rarity::Mended:
        return 0;
    }
    return 0;
}

int coming(const rules::FightView& view, const rules::Catalog& catalog)
{
    const bool dark = view.visibility == rules::Visibility::Dark;
    int total = 0;
    for (const rules::EnemyView& enemy : view.enemies)
    {
        const rules::Intention& intention = enemy.intention;
        if (!living(enemy) || !intention.acts)
        {
            continue;
        }
        if (intention.kind.has_value() &&
            *intention.kind != rules::MoveKind::Attack)
        {
            continue;   // a Guard move or a Trick brings nothing
        }
        if (intention.amount.has_value())
        {
            total += *intention.amount * intention.hits.value_or(1);
            continue;
        }

        // An Attack whose number the Dim hides, or a move the Dark hides
        const rules::EnemyDef* def = catalog.findEnemy(enemy.id);
        total += def == nullptr ? 0 : strongestAttack(*def, dark);
    }
    return total;
}

int strongestAttack(const rules::EnemyDef& enemy, bool dark)
{
    int strongest = 0;
    for (const rules::MoveDef& move : enemy.moves)
    {
        if (move.kind != rules::MoveKind::Attack)
        {
            continue;
        }
        int deals = 0;
        for (const rules::Effect& effect : move.effects)
        {
            if (effect.kind == rules::EffectKind::Damage)
            {
                const int extra = dark ? rules::DARK_EXTRA_DAMAGE : 0;
                deals += (effect.amount + extra) * effect.times;
            }
        }
        strongest = std::max(strongest, deals);
    }
    return strongest;
}

bool hurt(int health, int maxHealth)
{
    return health * 2 <= maxHealth;
}

bool hurtAtCamp(int health, int maxHealth)
{
    return health * 3 < maxHealth * 2;
}

}
