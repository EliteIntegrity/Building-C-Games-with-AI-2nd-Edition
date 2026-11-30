// How the card table plays out a choice's events, beat by beat, and where
// a card flies from and to, as Playback.h says.
#include "Playback.h"
#include <algorithm>   // std::max and std::find_if, for times and cards
#include "TableLayout.h"

namespace screen::table
{

namespace
{

// The box of a card in the hand, by its number, or none if it isn't there
draw::Box handBox(const Shown& shown, const rules::Card& card)
{
    for (std::size_t place = 0; place < shown.hand.size(); ++place)
    {
        if (shown.hand[place].number == card.number)
        {
            return cardBox(place, shown.hand.size(), false);
        }
    }
    return {};
}

// From Chapter 28: how far a card in the hand, by its number, is turned
// where it rests in the fan, or 0 if it isn't there
int handTurn(const Shown& shown, const rules::Card& card)
{
    for (std::size_t place = 0; place < shown.hand.size(); ++place)
    {
        if (shown.hand[place].number == card.number)
        {
            return cardTurn(place, shown.hand.size());
        }
    }
    return 0;
}

// Where a card that leaves the hand, or is being played, flies from
draw::Box leavingBox(const Shown& shown, const rules::Card& card, Ms now)
{
    if (shown.played.has_value() && shown.played->number == card.number)
    {
        return playedBox(shown, now);
    }
    return handBox(shown, card);
}

}

draw::Box enemyBox(const Shown& shown, std::size_t place, Ms now)
{
    const std::vector<std::size_t> places = onTable(shown, now);
    const std::vector<draw::Box> boxes = enemyBoxes(places.size());
    for (std::size_t box = 0; box < places.size(); ++box)
    {
        if (places[box] == place)
        {
            return boxes[box];
        }
    }
    return {};
}

draw::Box playedBox(const Shown& shown, Ms now)
{
    // From the look survey's Job 2, over the figure as the row puts it
    const std::vector<std::size_t> places = onTable(shown, now);
    std::vector<std::string> row;
    for (const std::size_t place : places)
    {
        row.push_back(shown.enemies[place].id);
    }
    for (std::size_t at = 0; at < places.size(); ++at)
    {
        if (static_cast<int>(places[at]) == shown.playedAt)
        {
            return centeredAt(middleOf(enemyParts(row, at).figure),
                              CARD_WIDTH * 3 / 5, CARD_HEIGHT * 3 / 5);
        }
    }
    return PLAY_SPOT;
}

bool Playback::playing() const
{
    return playing_;
}

void Playback::start(const Shown& from,
                     const std::vector<rules::Event>& events,
                     std::size_t first, const rules::FightView& end, Ms now,
                     int pace)
{
    shown_ = from;
    shown_.pace = pace;
    end_ = end;
    beats_.clear();
    next_ = 0;
    Ms at = now;
    ends_ = now;
    for (std::size_t place = first; place < events.size(); ++place)
    {
        const EventTiming timing = timingOf(events[place].kind, pace);
        Beat beat;
        beat.event = events[place];
        beat.start = at;
        beat.length = timing.length;
        beat.pace = pace;
        beats_.push_back(beat);
        ends_ = std::max(ends_, at + timing.length);
        at += timing.gap;
    }
    ends_ = std::max(ends_, at);
    playing_ = !beats_.empty();
    advance(now);
}

void Playback::advance(Ms now)
{
    while (next_ < beats_.size() && beats_[next_].start <= now)
    {
        applyNext(now);
    }
    if (next_ == beats_.size() && now >= ends_)
    {
        playing_ = false;
    }
}

void Playback::finish(Ms now)
{
    while (next_ < beats_.size())
    {
        applyNext(now);
    }
    beats_.clear();
    next_ = 0;
    playing_ = false;
}

const Shown& Playback::shown() const
{
    return shown_;
}

const std::vector<Beat>& Playback::beats() const
{
    return beats_;
}

std::size_t Playback::applied() const
{
    return next_;
}

bool Playback::leavesHand(int number) const
{
    using K = rules::EventKind;
    for (std::size_t place = next_; place < beats_.size(); ++place)
    {
        const rules::Event& event = beats_[place].event;
        const bool leaves = event.kind == K::Played ||
                            event.kind == K::Discarded ||
                            event.kind == K::UsedUp ||
                            event.kind == K::PutInPlay;
        if (leaves && event.card.number == number)
        {
            return true;
        }
    }
    return false;
}

void Playback::applyNext(Ms now)
{
    Beat& beat = beats_[next_];
    ++next_;
    const rules::Event& event = beat.event;
    const Ms at = std::min(beat.start, now);
    using K = rules::EventKind;

    // Where a card flies from is where it was before the event, and where
    // to, where it is after
    switch (event.kind)
    {
    case K::Played:
    case K::Discarded:
    case K::UsedUp:
    case K::PutInPlay:
        beat.from = leavingBox(shown_, event.card, at);
        beat.turnFrom = handTurn(shown_, event.card);
        break;
    case K::LightChanged:
        beat.lightBefore = shown_.light;
        break;
    default:
        break;
    }
    apply(shown_, event, end_, at);
    beat.flies = true;
    switch (event.kind)
    {
    case K::Drew:
        beat.from = DRAW_PILE;
        beat.to = handBox(shown_, event.card);
        beat.turnTo = handTurn(shown_, event.card);
        break;
    case K::Played:
        beat.to = playedBox(shown_, at);
        break;
    case K::Discarded:
        beat.to = DISCARD_PILE;
        break;
    case K::UsedUp:
        beat.to = USED_UP_PILE;
        break;
    case K::PutInPlay:
        beat.to = centeredAt({HERO_AREA.x + HERO_AREA.width / 2,
                              HERO_LIST_BOTTOM - CARD_HEIGHT / 4},
                             CARD_WIDTH / 2, CARD_HEIGHT / 2);
        break;
    case K::CardAdded:
        beat.from = PLAY_SPOT;
        beat.to = event.pile == rules::Pile::Hand
                      ? handBox(shown_, event.card)
                      : DISCARD_PILE;
        beat.turnTo = handTurn(shown_, event.card);
        break;
    case K::DrawPileRefilled:
        beat.from = DISCARD_PILE;
        beat.to = DRAW_PILE;
        break;
    default:
        beat.flies = false;
        break;
    }
    // A card that flies from nowhere, as one the table had lost track of
    // would, doesn't fly
    beat.flies = beat.flies && beat.from.width > 0 && beat.to.width > 0;
}

}
