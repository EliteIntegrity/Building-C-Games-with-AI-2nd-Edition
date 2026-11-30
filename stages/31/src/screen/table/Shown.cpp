// How the fight as the table shows it takes each event as its beat
// comes, as Shown.h says.
#include "Shown.h"
#include <algorithm>   // std::find_if and std::sort, for cards in piles
#include <cstddef>     // std::size_t, for places

namespace screen::table
{

namespace
{

// Takes the card with this number out of the pile, if it's there. Returns
// whether it was
bool takeOut(std::vector<rules::Card>& pile, const rules::Card& card)
{
    const auto found =
        std::find_if(pile.begin(), pile.end(), [&card](const rules::Card& c)
                     { return c.number == card.number; });
    if (found == pile.end())
    {
        return false;
    }
    pile.erase(found);
    return true;
}

// The draw pile in the order the View gives it, by number
void sortByNumber(std::vector<rules::Card>& pile)
{
    std::sort(pile.begin(), pile.end(),
              [](const rules::Card& a, const rules::Card& b)
              { return a.number < b.number; });
}

// The card being played, if it's this one, has gone where it goes
void landPlayed(Shown& shown, const rules::Card& card)
{
    if (shown.played.has_value() && shown.played->number == card.number)
    {
        shown.played.reset();
        shown.playedAt = rules::NO_TARGET;
    }
    else
    {
        takeOut(shown.hand, card);
    }
}

// From Chapter 22's review: what's left of an intention the View showed at
// a brighter Light once the Light falls to this visibility, since the table
// mustn't show what the lamp now hides. The Dark leaves only whether the
// enemy acts, and the Dim the kind of move too, as the View has them there,
// so its number, hits, parts and move go. A hero who sees in full in the
// Dim sees less only until the playing out is done, and the View shows all
ShownEnemy dimmed(ShownEnemy enemy, rules::Visibility lamp)
{
    rules::Intention left;
    left.acts = enemy.intention.acts;
    if (lamp != rules::Visibility::Dark)
    {
        left.kind = enemy.intention.kind;
    }
    enemy.intention = left;
    return enemy;
}

// The enemy an event is about, or nullptr if it's about the caver or no
// place the table has
ShownEnemy* enemyOf(Shown& shown, int who)
{
    if (who < 0 || static_cast<std::size_t>(who) >= shown.enemies.size())
    {
        return nullptr;
    }
    return &shown.enemies[static_cast<std::size_t>(who)];
}

// Applies an event that changes someone's numbers: health, Guard or
// statuses. Returns whether it was one
bool applyNumbers(Shown& shown, const rules::Event& event)
{
    ShownEnemy* enemy = enemyOf(shown, event.who);
    const bool hero = event.who == rules::HERO;
    int* health = hero ? &shown.health : (enemy ? &enemy->health : nullptr);
    int* guard = hero ? &shown.guard : (enemy ? &enemy->guard : nullptr);
    rules::StatusPoints* statuses =
        hero ? &shown.statuses : (enemy ? &enemy->statuses : nullptr);
    if (health == nullptr)
    {
        return false;
    }
    using K = rules::EventKind;
    switch (event.kind)
    {
    case K::GuardGained:
        *guard += event.amount;
        return true;
    case K::GuardLost:
        *guard -= event.amount;
        return true;
    case K::Damaged:
        *guard -= event.blocked;
        *health -= event.amount;
        return true;
    case K::Healed:
        *health += event.amount;
        return true;
    case K::HealthSet:
        *health = event.amount;
        return true;
    case K::StatusChanged:
        (*statuses)[event.status] += event.amount;
        return true;
    default:
        return false;
    }
}

// Adds a line to the differences when the shown number isn't the View's
void compare(std::vector<std::string>& lines, const std::string& what,
             int shown, int view)
{
    if (shown != view)
    {
        lines.push_back(what + ": shown " + std::to_string(shown) +
                        ", View " + std::to_string(view));
    }
}

// Adds a line to the differences when the shown statuses aren't the View's
void compareStatuses(std::vector<std::string>& lines, const std::string& who,
                     const rules::StatusPoints& shown,
                     const rules::StatusPoints& view)
{
    for (const rules::Status status : rules::STATUSES)
    {
        compare(lines,
                who + " status " +
                    std::to_string(static_cast<int>(status)),
                shown[status], view[status]);
    }
}

// Adds a line to the differences when a shown pile isn't the View's
void comparePile(std::vector<std::string>& lines, const std::string& what,
                 const std::vector<rules::Card>& shown,
                 const std::vector<rules::Card>& view)
{
    if (shown != view)
    {
        lines.push_back(what + ": shown " + std::to_string(shown.size()) +
                        " cards, View " + std::to_string(view.size()) +
                        ", or not the same cards");
    }
}

}

rules::Visibility visibilityOf(int light)
{
    if (light >= rules::BRIGHT_LIGHT)
    {
        return rules::Visibility::Bright;
    }
    return light > 0 ? rules::Visibility::Dim : rules::Visibility::Dark;
}

bool alive(const ShownEnemy& enemy)
{
    return enemy.health > 0;
}

std::vector<std::size_t> onTable(const Shown& shown, Ms now)
{
    const Ms fall = timingOf(rules::EventKind::Died, shown.pace).length;
    std::vector<std::size_t> places;
    for (std::size_t place = 0; place < shown.enemies.size(); ++place)
    {
        const ShownEnemy& enemy = shown.enemies[place];
        if (alive(enemy) || (enemy.diedAt >= 0 && now < enemy.diedAt + fall))
        {
            places.push_back(place);
        }
    }
    return places;
}

Shown shownOf(const rules::FightView& view,
              const std::vector<rules::Event>& events)
{
    Shown shown;
    shown.health = view.health;
    shown.maxHealth = view.maxHealth;
    shown.guard = view.guard;
    shown.stamina = view.stamina;
    shown.light = view.light;
    shown.turn = view.turn;
    shown.over = view.over;
    shown.won = view.won;
    shown.statuses = view.statuses;
    shown.hand = view.hand;
    shown.drawPile = view.drawPile;
    shown.discardPile = view.discardPile;
    shown.usedUpPile = view.usedUpPile;
    shown.inPlay = view.inPlay;
    shown.finds = view.finds;
    for (const rules::EnemyView& enemy : view.enemies)
    {
        ShownEnemy one;
        one.id = enemy.id;
        one.health = enemy.health;
        one.maxHealth = enemy.maxHealth;
        one.guard = enemy.guard;
        one.statuses = enemy.statuses;
        one.intention = enemy.intention;
        shown.enemies.push_back(one);
    }

    // From the latest event back to the caver's last TurnEnded
    for (auto event = events.rbegin(); event != events.rend(); ++event)
    {
        if (event->kind == rules::EventKind::TurnEnded)
        {
            break;
        }
        ShownEnemy* enemy = enemyOf(shown, event->who);
        if (event->kind == rules::EventKind::Arrived && enemy != nullptr)
        {
            enemy->arrived = true;
        }
    }
    return shown;
}

void apply(Shown& shown, const rules::Event& event,
           const rules::FightView& end, Ms now)
{
    if (applyNumbers(shown, event))
    {
        return;
    }
    using K = rules::EventKind;
    switch (event.kind)
    {
    case K::TurnStarted:
        shown.turn = event.amount;
        break;
    case K::TurnEnded:
        for (ShownEnemy& enemy : shown.enemies)
        {
            enemy.arrived = false;
        }
        break;
    case K::Drew:
        takeOut(shown.drawPile, event.card);
        shown.hand.push_back(event.card);
        break;
    case K::Played:
        takeOut(shown.hand, event.card);
        shown.played = event.card;
        shown.playedAt = event.who;
        break;
    case K::Discarded:
        landPlayed(shown, event.card);
        shown.discardPile.push_back(event.card);
        break;
    case K::UsedUp:
        landPlayed(shown, event.card);
        shown.usedUpPile.push_back(event.card);
        break;
    case K::PutInPlay:
        landPlayed(shown, event.card);
        shown.inPlay.push_back(event.card);
        break;
    case K::CardAdded:
        (event.pile == rules::Pile::Hand ? shown.hand : shown.discardPile)
            .push_back(event.card);
        break;
    case K::DrawPileRefilled:
        shown.drawPile.insert(shown.drawPile.end(),
                              shown.discardPile.begin(),
                              shown.discardPile.end());
        shown.discardPile.clear();
        sortByNumber(shown.drawPile);
        break;
    case K::StaminaChanged:
        shown.stamina += event.amount;
        break;
    case K::LightChanged:
    {
        // From Chapter 22's review, a Light that falls past the Bright or
        // the Dim hides what it no longer shows of every intention
        const rules::Visibility was = visibilityOf(shown.light);
        shown.light += event.amount;
        const rules::Visibility lit = visibilityOf(shown.light);
        if (static_cast<int>(lit) > static_cast<int>(was))
        {
            for (ShownEnemy& enemy : shown.enemies)
            {
                enemy = dimmed(enemy, lit);
            }
        }
        break;
    }
    case K::Died:
        if (ShownEnemy* enemy = enemyOf(shown, event.who))
        {
            enemy->diedAt = now;
        }
        break;
    case K::EnemyMoved:
        if (ShownEnemy* enemy = enemyOf(shown, event.who))
        {
            enemy->moved = true;
        }
        break;
    case K::Arrived:
    {
        // It takes the next place, at the right-hand end
        const auto place = static_cast<std::size_t>(event.who);
        ShownEnemy one;
        one.id = place < end.enemies.size() ? end.enemies[place].id : "";
        one.health = event.amount;
        one.maxHealth = event.amount;
        one.arrived = true;
        one.arrivedAt = now;
        one.intention.acts = false;
        shown.enemies.resize(std::max(shown.enemies.size(), place + 1));
        shown.enemies[place] = one;
        break;
    }
    case K::FindBroke:
    {
        const auto place = static_cast<std::size_t>(event.amount);
        if (place < shown.finds.size())
        {
            shown.finds[place].broken = true;
        }
        break;
    }
    case K::FightWon:
        shown.over = true;
        shown.won = true;
        break;
    case K::FightLost:
        shown.over = true;
        break;
    default:
        break;
    }
}

std::vector<std::string> differences(const Shown& shown,
                                     const rules::FightView& view)
{
    std::vector<std::string> lines;
    compare(lines, "health", shown.health, view.health);
    compare(lines, "most health", shown.maxHealth, view.maxHealth);
    compare(lines, "Guard", shown.guard, view.guard);
    compare(lines, "Stamina", shown.stamina, view.stamina);
    compare(lines, "Light", shown.light, view.light);
    compare(lines, "turn", shown.turn, view.turn);
    compare(lines, "over", shown.over, view.over);
    compare(lines, "won", shown.won, view.won);
    compareStatuses(lines, "your", shown.statuses, view.statuses);
    comparePile(lines, "hand", shown.hand, view.hand);
    comparePile(lines, "draw pile", shown.drawPile, view.drawPile);
    comparePile(lines, "discard pile", shown.discardPile, view.discardPile);
    comparePile(lines, "used-up pile", shown.usedUpPile, view.usedUpPile);
    comparePile(lines, "in play", shown.inPlay, view.inPlay);
    if (shown.finds != view.finds)
    {
        lines.push_back("finds: not the View's");
    }
    if (shown.played.has_value())
    {
        lines.push_back("a played card never went to a pile");
    }
    compare(lines, "enemies", static_cast<int>(shown.enemies.size()),
            static_cast<int>(view.enemies.size()));
    for (std::size_t place = 0;
         place < shown.enemies.size() && place < view.enemies.size();
         ++place)
    {
        const ShownEnemy& one = shown.enemies[place];
        const rules::EnemyView& seen = view.enemies[place];
        const std::string who = "enemy " + std::to_string(place);
        if (one.id != seen.id)
        {
            lines.push_back(who + ": shown " + one.id + ", View " + seen.id);
        }
        compare(lines, who + " health", one.health, seen.health);
        compare(lines, who + " most health", one.maxHealth, seen.maxHealth);
        compare(lines, who + " Guard", one.guard, seen.guard);
        compareStatuses(lines, who, one.statuses, seen.statuses);
    }
    return lines;
}

}
