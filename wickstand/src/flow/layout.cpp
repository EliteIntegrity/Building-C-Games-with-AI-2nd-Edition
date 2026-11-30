// How the view fits a window of any size, and where the cards sit in it.
#include "flow/layout.h"

#include <algorithm>
#include <cmath>

namespace {

// A card's width and height, the gap between two cards, and the height of
// their top edges, all in the view's pixels.
constexpr float kCardWidth = 160.0f;
constexpr float kCardHeight = 150.0f;
constexpr float kCardGap = 16.0f;
constexpr float kCardTop = 80.0f;

} // namespace

// Fits the view to a window as large as it can be in whole steps.
ViewFit fitView(int32_t windowWidth, int32_t windowHeight) {
    ViewFit fit;
    if (windowWidth <= 0 || windowHeight <= 0) {
        return fit;
    }
    int32_t whole = std::min(windowWidth / kViewWidth,
                             windowHeight / kViewHeight);
    if (whole >= 1) {
        fit.scale = static_cast<float>(whole);
    } else {
        fit.scale = std::min(static_cast<float>(windowWidth) / kViewWidth,
                             static_cast<float>(windowHeight) / kViewHeight);
    }
    fit.width = kViewWidth * fit.scale;
    fit.height = kViewHeight * fit.scale;
    fit.x = std::floor((static_cast<float>(windowWidth) - fit.width) / 2.0f);
    fit.y =
        std::floor((static_cast<float>(windowHeight) - fit.height) / 2.0f);
    return fit;
}

// Turns a point in a window into the view's own pixels.
Vec2 toView(const ViewFit& fit, Vec2 point) {
    if (fit.scale <= 0.0f) {
        return Vec2{-1.0f, -1.0f};
    }
    return Vec2{(point.x - fit.x) / fit.scale, (point.y - fit.y) / fit.scale};
}

// Says whether a point is inside a box.
bool inside(const Box& box, Vec2 point) {
    return point.x >= box.x && point.x < box.x + box.w && point.y >= box.y &&
           point.y < box.y + box.h;
}

// Returns where a card sits in the view, by its place.
Box cardBox(int32_t place) {
    float row = kCards * kCardWidth + (kCards - 1) * kCardGap;
    float left = (static_cast<float>(kViewWidth) - row) / 2.0f;
    return Box{left + static_cast<float>(place) * (kCardWidth + kCardGap),
               kCardTop, kCardWidth, kCardHeight};
}

// Returns the place of the card a point in the view is on, or -1.
int32_t cardAt(Vec2 point) {
    for (int32_t place = 0; place < kCards; ++place) {
        if (inside(cardBox(place), point)) {
            return place;
        }
    }
    return -1;
}
