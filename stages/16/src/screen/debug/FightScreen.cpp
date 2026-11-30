#include "FightScreen.h"
#include <cstddef>   // std::size_t, for places in the hand and the fight
#include <vector>    // std::vector, for the enemies in the row
#include <SDL3/SDL.h>
#include "DebugDraw.h"
#include "EnemyDraw.h"
#include "FightDraw.h"
#include "rules/Card.h"
#include "rules/View.h"

namespace screen::debug
{

FightScreen::FightScreen(const rules::Catalog& catalog) : catalog_(catalog)
{
}

void FightScreen::reset()
{
    picked_ = NO_CARD;
    pressed_ = Spot{};
}

void FightScreen::dropPress()
{
    pressed_ = Spot{};
}

FightScreen::Asked FightScreen::handle(const SDL_Event& event,
                                       const rules::Fight& fight)
{
    const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
    const bool up = event.type == SDL_EVENT_MOUSE_BUTTON_UP;
    if ((!down && !up) || event.button.button != SDL_BUTTON_LEFT)
    {
        return Asked{};
    }
    const draw::Point point = pointAt(event.button.x, event.button.y);
    if (down)
    {
        press(point, fight);
        return Asked{};
    }
    return release(point, fight);
}

void FightScreen::press(draw::Point point, const rules::Fight& fight)
{
    pressed_ = spotAt(point, fight);
}

FightScreen::Asked FightScreen::release(draw::Point point,
                                        const rules::Fight& fight)
{
    // A click counts if it begins and ends on the same spot
    const Spot pressed = pressed_;
    pressed_ = Spot{};
    const Spot released = spotAt(point, fight);
    if (released != pressed)
    {
        return Asked{};
    }
    return click(released, fight);
}

void FightScreen::draw(draw::Canvas& canvas, const rules::Fight& fight,
                       const std::string& note) const
{
    const rules::FightView view = fight.view();

    // The cave is all the lamp lights, so the rest stays clear to read
    canvas.fillBox(draw::SCREEN, CAVE);
    canvas.lightScreen(view.light);
    drawHeading(canvas, view);
    drawHero(canvas, view, catalog_);

    // The row may leave out the dead, so each box knows its enemy's place,
    // and the events say which enemies have just arrived
    const std::vector<std::size_t> shown = enemiesShown(view);
    const std::vector<bool> arrived =
        newArrivals(fight.events(), view.enemies.size());
    for (std::size_t box = 0; box < shown.size(); ++box)
    {
        const std::size_t place = shown[box];
        const bool target =
            picked_ != NO_CARD &&
            fight.canApply(
                rules::Choice::play(picked_, static_cast<int>(place)));
        drawEnemy(canvas, enemyArea(box, shown.size()), view, place,
                  catalog_, target, arrived[place]);
    }
    drawEvents(canvas, fight.events(), view, catalog_);
    drawNote(canvas, note);

    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        const int at = static_cast<int>(place);
        const bool lifted =
            at == picked_ || pressed_ == Spot{Spot::Kind::Card, at};
        drawCard(canvas, cardArea(place, view.hand.size(), at == picked_),
                 view.hand[place], catalog_, playable(at, fight), lifted);
    }

    drawButton(canvas, LOG_BUTTON_AREA, "Fight Log", true,
               pressed_ == Spot{Spot::Kind::Log});
    const bool pressed = pressed_ == Spot{Spot::Kind::Button};
    if (view.over)
    {
        drawButton(canvas, BUTTON_AREA, "New Fight", true, pressed);
    }
    else
    {
        drawButton(canvas, BUTTON_AREA, "End Turn",
                   fight.canApply(rules::Choice::endTurn()), pressed);
    }
}

FightScreen::Spot FightScreen::spotAt(draw::Point point,
                                      const rules::Fight& fight) const
{
    if (BUTTON_AREA.contains(point))
    {
        return Spot{Spot::Kind::Button};
    }
    if (LOG_BUTTON_AREA.contains(point))
    {
        return Spot{Spot::Kind::Log};
    }

    const rules::FightView view = fight.view();
    const std::vector<std::size_t> shown = enemiesShown(view);
    for (std::size_t box = 0; box < shown.size(); ++box)
    {
        if (enemyArea(box, shown.size()).contains(point))
        {
            return Spot{Spot::Kind::Enemy, static_cast<int>(shown[box])};
        }
    }
    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        const int at = static_cast<int>(place);
        if (cardArea(place, view.hand.size(), at == picked_).contains(point))
        {
            return Spot{Spot::Kind::Card, at};
        }
    }
    return Spot{};
}

FightScreen::Asked FightScreen::click(const Spot& spot,
                                      const rules::Fight& fight)
{
    switch (spot.kind)
    {
    case Spot::Kind::Card:
        return clickCard(spot.place, fight);

    case Spot::Kind::Enemy:
    {
        // The picked-up card is played at the enemy, if it can be. If not,
        // it stays picked up
        const rules::Choice choice = rules::Choice::play(picked_, spot.place);
        if (picked_ != NO_CARD && fight.canApply(choice))
        {
            picked_ = NO_CARD;
            return Asked{Asked::Kind::Choose, choice};
        }
        return Asked{};
    }

    case Spot::Kind::Button:
        // Once the fight is over, the button leaves it
        picked_ = NO_CARD;
        if (fight.view().over)
        {
            return Asked{Asked::Kind::Leave};
        }
        if (fight.canApply(rules::Choice::endTurn()))
        {
            return Asked{Asked::Kind::Choose, rules::Choice::endTurn()};
        }
        return Asked{};

    case Spot::Kind::Log:
        // The picked-up card stays picked up, for when the log closes
        return Asked{Asked::Kind::OpenLog};

    case Spot::Kind::Nothing:
        // A click on nothing puts the picked-up card back
        picked_ = NO_CARD;
        return Asked{};
    }
    return Asked{};
}

FightScreen::Asked FightScreen::clickCard(int place,
                                          const rules::Fight& fight)
{
    // A click on the picked-up card puts it back
    if (place == picked_)
    {
        picked_ = NO_CARD;
        return Asked{};
    }

    picked_ = NO_CARD;
    const rules::FightView view = fight.view();
    const rules::Card& card = view.hand[static_cast<std::size_t>(place)];
    const rules::CardDef* def = catalog_.findCard(card.id);
    if (def == nullptr)
    {
        return Asked{};
    }
    if (!rules::needsTarget(*def))
    {
        const rules::Choice choice =
            rules::Choice::play(place, rules::NO_TARGET);
        if (fight.canApply(choice))
        {
            return Asked{Asked::Kind::Choose, choice};
        }
    }
    else if (playable(place, fight))
    {
        picked_ = place;
    }
    return Asked{};
}

bool FightScreen::playable(int place, const rules::Fight& fight) const
{
    if (fight.canApply(rules::Choice::play(place, rules::NO_TARGET)))
    {
        return true;
    }
    const int enemies = static_cast<int>(fight.view().enemies.size());
    for (int target = 0; target < enemies; ++target)
    {
        if (fight.canApply(rules::Choice::play(place, target)))
        {
            return true;
        }
    }
    return false;
}

}
