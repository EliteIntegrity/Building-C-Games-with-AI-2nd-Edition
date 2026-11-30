#include "CardTable.h"
#include "TableLayout.h"
#include "rules/Card.h"

// How the card table takes a mouse, a finger and Ctrl+Z: what a press, a
// drag and a release land on, and what each asks. From Chapter 20, each
// plays its own cue: a card picked up, by a click or a drag, plays
// UiPickUp, and one that goes back to the hand unplayed, UiPutBack; and a
// click on a button that does something, or on a pile, plays UiClick, but
// for the log's, whose page plays UiPage as it opens. A card that's played
// plays nothing of its own, since its Played event's cue carries it

namespace screen::table
{

using sound::Cue;

void CardTable::press(draw::Point point, const rules::Fight& fight, Ms now)
{
    update(fight, now);
    pressing_ = true;
    pressAt_ = point;
    pressTime_ = now;
    pointer_ = point;
    dragging_ = false;

    // A press while it plays a choice out finishes that, and no more,
    // unless it's on a button, which stays where it was, and is pressed
    const bool playing = playback_.playing();
    finish(fight, now);
    pressed_ = pile_ != PileKind::None ? Spot{Spot::Kind::Pile}
                                       : spotAt(point);
    using K = Spot::Kind;
    skipping_ = playing && pressed_.kind != K::EndTurn &&
                pressed_.kind != K::Undo && pressed_.kind != K::Log;
}

void CardTable::point(draw::Point point, const rules::Fight& fight, Ms now)
{
    update(fight, now);
    pointer_ = point;
    pointing_ = true;
    if (pressing_ && !skipping_ && !dragging_ &&
        pressed_.kind == Spot::Kind::Card && movedFar(pressAt_, point) &&
        playable(pressed_.place, fight))
    {
        dragging_ = true;
        if (picked_ != pressed_.place)
        {
            sound().play(Cue::UiPickUp);
        }
        picked_ = pressed_.place;
    }
}

void CardTable::pointerGone()
{
    pointing_ = false;
}

CardTable::Asked CardTable::release(draw::Point point,
                                    const rules::Fight& fight, Ms now)
{
    update(fight, now);
    pointer_ = point;
    if (!pressing_)
    {
        return Asked{};
    }
    pressing_ = false;
    if (skipping_)
    {
        skipping_ = false;
        return Asked{};
    }
    if (pile_ != PileKind::None)
    {
        pile_ = PileKind::None;
        return Asked{};
    }
    if (dragging_)
    {
        dragging_ = false;
        return drop(point, fight);
    }

    // A click counts if it begins and ends on the same thing, and a long
    // press on something explained only explains it
    const Spot released = spotAt(point);
    if (released != pressed_)
    {
        return Asked{};
    }
    const Scene scene = sceneOf(fight, "", now);
    if (now - pressTime_ >= LONG_PRESS &&
        tipAt(pressAt_, scene).kind != Tip::Kind::None)
    {
        return Asked{};
    }
    return click(released, fight);
}

CardTable::Asked CardTable::takeBack(const rules::Fight& fight, Ms now)
{
    update(fight, now);
    finish(fight, now);
    if (!fight.canTakeBack())
    {
        return Asked{};
    }
    picked_ = -1;
    sound().play(Cue::UiClick);
    return Asked{Asked::Kind::TakeBack};
}

CardTable::Spot CardTable::spotAt(draw::Point point) const
{
    using K = Spot::Kind;
    const Shown& now = shown();
    if (END_TURN_BUTTON.contains(point))
    {
        return Spot{K::EndTurn};
    }
    if (UNDO_BUTTON.contains(point))
    {
        return Spot{K::Undo};
    }
    if (LOG_BUTTON.contains(point))
    {
        return Spot{K::Log};
    }
    if (DRAW_PILE.contains(point))
    {
        return Spot{K::DrawPile};
    }
    if (DISCARD_PILE.contains(point))
    {
        return Spot{K::DiscardPile};
    }
    if (USED_UP_PILE.contains(point))
    {
        return Spot{K::UsedUp};
    }

    // The card picked up is over the rest, and each card over the one
    // before it, where they overlap
    const std::size_t count = now.hand.size();
    if (picked_ >= 0 &&
        cardBox(static_cast<std::size_t>(picked_), count, true)
            .contains(point))
    {
        return Spot{K::Card, picked_};
    }
    for (std::size_t place = count; place-- > 0;)
    {
        if (static_cast<int>(place) != picked_ &&
            cardBox(place, count, false).contains(point))
        {
            return Spot{K::Card, static_cast<int>(place)};
        }
    }

    const std::vector<std::size_t> places = onTable(now, 0);
    const std::vector<draw::Box> boxes = enemyBoxes(places.size());
    for (std::size_t box = 0; box < places.size(); ++box)
    {
        if (boxes[box].contains(point))
        {
            return Spot{K::Enemy, static_cast<int>(places[box])};
        }
    }
    if (point.y >= LIGHT_AREA.y + LIGHT_AREA.height + 6 &&
        point.y < HAND_TOP && point.x >= HERO_AREA.x + HERO_AREA.width)
    {
        return Spot{K::Above};
    }
    return Spot{};
}

CardTable::Asked CardTable::click(const Spot& spot,
                                  const rules::Fight& fight)
{
    using K = Spot::Kind;
    const int was = picked_;
    switch (spot.kind)
    {
    case K::Card:
        // A click on the card picked up puts it back, and on another picks
        // that one up, if it can be played
        picked_ = spot.place != picked_ && playable(spot.place, fight)
                      ? spot.place
                      : -1;
        if (picked_ >= 0 || was >= 0)
        {
            sound().play(picked_ >= 0 ? Cue::UiPickUp : Cue::UiPutBack);
        }
        return Asked{};
    case K::Enemy:
        return picked_ >= 0 ? playPicked(spot.place, fight) : Asked{};
    case K::Above:
        if (picked_ >= 0)
        {
            const Asked asked = playPicked(rules::NO_TARGET, fight);
            if (asked.kind == Asked::Kind::Nothing)
            {
                picked_ = -1;   // a card that needs a target goes back
                sound().play(Cue::UiPutBack);
            }
            return asked;
        }
        return Asked{};
    case K::EndTurn:
        picked_ = -1;
        if (fight.view().over)
        {
            sound().play(Cue::UiClick);
            return Asked{Asked::Kind::Leave};
        }
        if (fight.canApply(rules::Choice::endTurn()))
        {
            sound().play(Cue::UiClick);
            return Asked{Asked::Kind::Choose, rules::Choice::endTurn()};
        }
        return Asked{};
    case K::Undo:
        if (!fight.canTakeBack())
        {
            return Asked{};
        }
        picked_ = -1;
        sound().play(Cue::UiClick);
        return Asked{Asked::Kind::TakeBack};
    case K::Log:
        return Asked{Asked::Kind::OpenLog};
    case K::DrawPile:
    case K::DiscardPile:
    case K::UsedUp:
        pile_ = spot.kind == K::DrawPile
                    ? PileKind::Draw
                    : (spot.kind == K::DiscardPile ? PileKind::Discard
                                                   : PileKind::UsedUp);
        sound().play(Cue::UiClick);
        return Asked{};
    case K::Pile:
    case K::Nothing:
        picked_ = -1;
        if (was >= 0)
        {
            sound().play(Cue::UiPutBack);
        }
        return Asked{};
    }
    return Asked{};
}

CardTable::Asked CardTable::drop(draw::Point point,
                                 const rules::Fight& fight)
{
    const Spot spot = spotAt(point);
    Asked asked;
    if (spot.kind == Spot::Kind::Enemy)
    {
        asked = playPicked(spot.place, fight);
    }
    else if (spot.kind == Spot::Kind::Above)
    {
        asked = playPicked(rules::NO_TARGET, fight);
    }

    // A card let go anywhere it can't be played goes back to the hand
    picked_ = -1;
    if (asked.kind == Asked::Kind::Nothing)
    {
        sound().play(Cue::UiPutBack);
    }
    return asked;
}

CardTable::Asked CardTable::playPicked(int target, const rules::Fight& fight)
{
    const rules::FightView view = fight.view();
    if (picked_ < 0 || static_cast<std::size_t>(picked_) >= view.hand.size())
    {
        return Asked{};
    }
    const rules::CardDef* def =
        catalog_.findCard(view.hand[static_cast<std::size_t>(picked_)].id);
    if (def == nullptr)
    {
        return Asked{};
    }

    // A card that needs no target is played wherever it's put above the
    // hand, an enemy's box among those places
    const int at = rules::needsTarget(*def) ? target : rules::NO_TARGET;
    if (at == rules::NO_TARGET && rules::needsTarget(*def))
    {
        return Asked{};
    }
    const rules::Choice choice = rules::Choice::play(picked_, at);
    if (!fight.canApply(choice))
    {
        return Asked{};
    }
    picked_ = -1;
    return Asked{Asked::Kind::Choose, choice};
}

bool CardTable::playable(int place, const rules::Fight& fight) const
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
