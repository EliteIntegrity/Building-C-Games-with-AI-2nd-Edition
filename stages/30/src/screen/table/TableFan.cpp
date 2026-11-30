// From Chapter 28: where each card of the fanned hand rests, how it's
// turned, and whether a point is on it, as TableLayout.h says. From the look
// survey's Job 2, in a file of its own, apart from the enemies' row.
#include <algorithm>   // std::min and std::clamp, for the fan's boxes
#include <cmath>       // std::cos and std::sin, for a turned card
#include "TableLayout.h"

namespace screen::table
{

namespace
{

// From Chapter 28: how far the middle of the card at this place in a hand of
// this many is from the hand's middle, across: CARD_STEP apart, or closer
// so the ends are no more than FAN_WIDTH apart
int offMiddle(std::size_t place, std::size_t count)
{
    const int n = static_cast<int>(count);
    const int at = static_cast<int>(place);
    const int step = n > 1 ? std::min(CARD_STEP, FAN_WIDTH / (n - 1)) : 0;
    return (2 * at - (n - 1)) * step / 2;
}

}

draw::Box cardBox(std::size_t place, std::size_t count, bool lifted)
{
    // On the arc, a card off the middle by off is lower by off squared
    // over its width, near enough for an arc so much wider than the hand
    const int off = offMiddle(place, count);
    const int x = HAND_MIDDLE + off - CARD_WIDTH / 2;
    if (lifted)
    {
        return {std::clamp(x, RISE_MARGIN,
                           draw::SCREEN_WIDTH - RISE_MARGIN - CARD_WIDTH),
                HAND_TOP - LIFT, CARD_WIDTH, CARD_HEIGHT};
    }
    return {x, HAND_TOP + off * off / (2 * FAN_RADIUS), CARD_WIDTH,
            CARD_HEIGHT};
}

int cardTurn(std::size_t place, std::size_t count)
{
    // As the arc turns where the card's middle is: by its distance along
    // the arc over the arc's radius, in thousandths of a radian
    return offMiddle(place, count) * 1000 / FAN_RADIUS;
}

bool onCard(draw::Point point, const draw::Box& box, int turn)
{
    // The point, turned back about the box's middle, as the card was
    // turned, is in the box if it's no further across or down from the
    // middle than the box's sides, its far edges the next box's, as a
    // Box's are
    const double radians = static_cast<double>(turn) / 1000.0;
    const double dx = point.x + 0.5 - (box.x + box.width / 2);
    const double dy = point.y + 0.5 - (box.y + box.height / 2);
    const double across = dx * std::cos(radians) + dy * std::sin(radians);
    const double down = -dx * std::sin(radians) + dy * std::cos(radians);
    return across >= -box.width / 2.0 && across < box.width / 2.0 &&
           down >= -box.height / 2.0 && down < box.height / 2.0;
}

}
