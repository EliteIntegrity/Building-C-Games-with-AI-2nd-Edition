// How the card table takes a mouse, a finger and Ctrl+Z, as CardTable.h
// says.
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
    left_ = false;
    pressAt_ = point;
    pressTime_ = now;
    pointer_ = point;
    dragging_ = false;
    follow();

    // From playtest 4, a press that the hand answers at once leaves the
    // playing out running, so a card can be picked up the moment the last
    // one's played
    const bool playing = playback_.playing();
    const Spot spot = pile_ != PileKind::None ? Spot{Spot::Kind::Pile}
                                              : spotAt(point);
    if (playing && answersAtOnce(spot, fight))
    {
        pressed_ = spot;
        skipping_ = false;
        return;
    }

    // Any other press while it plays a choice out finishes that, and no
    // more, unless it's on a button, which stays where it was, and is
    // pressed
    finish(fight, now);
    follow();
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
    left_ = false;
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
    follow();
}

void CardTable::leave()
{
    // A press under way goes on, and only its release ends it. From
    // Chapter 28, the card the pointer was on goes back into the fan
    pointing_ = false;
    left_ = true;
    risen_ = -1;
}

void CardTable::cancelPress()
{
    // From Part 4's review, a card being dragged goes back to the hand, as
    // one let go where it can't be played does, and nothing else is done
    if (pressing_ && dragging_)
    {
        picked_ = -1;
        sound().play(Cue::UiPutBack);
    }
    pressing_ = false;
    dragging_ = false;
    skipping_ = false;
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
    const Scene scene = sceneNow();

    // From the look survey's Job 6, a lost fight's box is over the rest,
    // and its button leaves the fight, as End Turn's place did, and from
    // playtest 11 a won fight's too, its box where it was last drawn
    if (endShown(scene))
    {
        if (END_BUTTON.contains(point))
        {
            return Spot{K::EndTurn};
        }
        if (endFrame_.contains(point))
        {
            return Spot{};
        }
    }

    // The card picked up is over the rest, and from Chapter 28 the card
    // risen under the pointer, which keeps its place in the fan too, so it
    // stays risen while the pointer is there; and each card in the fan over
    // the one before it, where they overlap, turned as it's drawn. The
    // cards are where they're shown, and a spot names each by its place in
    // the View's hand. From the fan's seams, the hand comes first, since
    // it's drawn over the buttons and the piles, and a card picked up or
    // risen near the fan's ends is over Undo or End Turn; and a card flying
    // into the hand is found only once it's there, where it's drawn
    const std::vector<rules::Card>& hand = now.hand;
    const std::size_t count = hand.size();
    const auto here = [&](int place)
    {
        return place >= 0 && static_cast<std::size_t>(place) < count &&
               !flyingIn(scene, hand[static_cast<std::size_t>(place)]);
    };
    const int lifted = shownPlace(picked_);
    int risen = -1;
    for (std::size_t place = 0; place < count; ++place)
    {
        risen = hand[place].number == risen_ ? static_cast<int>(place)
                                             : risen;
    }
    const auto cardSpot = [&](std::size_t place)
    {
        return Spot{K::Card, viewPlace(static_cast<int>(place)),
                    hand[place].number};
    };
    for (const int up : {lifted, risen})
    {
        if (here(up) &&
            cardBox(static_cast<std::size_t>(up), count, true)
                .contains(point))
        {
            return cardSpot(static_cast<std::size_t>(up));
        }
    }
    if (here(risen) && risen != lifted &&
        onCard(point, cardBox(static_cast<std::size_t>(risen), count, false),
               cardTurn(static_cast<std::size_t>(risen), count)))
    {
        return cardSpot(static_cast<std::size_t>(risen));
    }
    for (std::size_t place = count; place-- > 0;)
    {
        const int at = static_cast<int>(place);
        if (at != lifted && at != risen && here(at) &&
            onCard(point, cardBox(place, count, false),
                   cardTurn(place, count)))
        {
            return cardSpot(place);
        }
    }

    if (END_TURN_BUTTON.contains(point) && !endShown(scene))
    {
        return Spot{K::EndTurn};
    }

    // From the look survey's Job 6, a run has no Undo, so where it would be
    // is the table, as drawn
    const bool hasUndo = fight_ == nullptr ||
                         fight_->takeBackRefusal().reason !=
                             rules::TakeBackReason::NotAllowed;
    if (UNDO_BUTTON.contains(point) && hasUndo)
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

    // From Part 5's review, an enemy is where it's drawn at the time the
    // table last took the fight in, so a fallen one leaves the row to the
    // rest as soon as it's drawn so, while later beats are still to come
    const int enemy = enemyAt(scene, point);
    if (enemy >= 0)
    {
        return Spot{K::Enemy, enemy};
    }
    if (point.y >= LIGHT_AREA.y + LIGHT_AREA.height + 6 &&
        point.y < HAND_TOP && point.x >= HERO_AREA.x + HERO_AREA.width)
    {
        return Spot{K::Above};
    }
    return Spot{};
}

void CardTable::follow()
{
    if (!pointing_ || dragging_ || pile_ != PileKind::None)
    {
        risen_ = -1;
        return;
    }
    const Spot spot = spotAt(pointer_);
    risen_ = spot.kind == Spot::Kind::Card ? spot.number : -1;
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

bool CardTable::answersAtOnce(const Spot& spot,
                              const rules::Fight& fight) const
{
    switch (spot.kind)
    {
    case Spot::Kind::Card:
        return spot.place >= 0 && playable(spot.place, fight) &&
               !playback_.leavesHand(
                   end_.hand[static_cast<std::size_t>(spot.place)].number);
    case Spot::Kind::Enemy:
    case Spot::Kind::Above:
        return picked_ >= 0;
    default:
        return false;
    }
}

int CardTable::shownPlace(int place) const
{
    if (place < 0 || static_cast<std::size_t>(place) >= end_.hand.size())
    {
        return -1;
    }
    const int number = end_.hand[static_cast<std::size_t>(place)].number;
    const std::vector<rules::Card>& hand = shown().hand;
    for (std::size_t at = 0; at < hand.size(); ++at)
    {
        if (hand[at].number == number)
        {
            return static_cast<int>(at);
        }
    }
    return -1;
}

int CardTable::viewPlace(int place) const
{
    const std::vector<rules::Card>& hand = shown().hand;
    if (place < 0 || static_cast<std::size_t>(place) >= hand.size())
    {
        return -1;
    }
    const int number = hand[static_cast<std::size_t>(place)].number;
    for (std::size_t at = 0; at < end_.hand.size(); ++at)
    {
        if (end_.hand[at].number == number)
        {
            return static_cast<int>(at);
        }
    }
    return -1;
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
