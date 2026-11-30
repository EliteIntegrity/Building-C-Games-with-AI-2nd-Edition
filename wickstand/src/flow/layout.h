// The layout that drawing and clicking share: the 640 by 360 view, where
// the cards sit in it, and how it fits a window of any size.
#pragma once

#include <cstdint>

#include "base/vec2.h"

// The view's width, in its own pixels.
inline constexpr int32_t kViewWidth = 640;

// The view's height, in its own pixels.
inline constexpr int32_t kViewHeight = 360;

// How many cards a new level offers, side by side.
inline constexpr int32_t kCards = 3;

// Where the view sits in a window, in the window's pixels.
struct ViewFit {
    float x = 0.0f;       // the view's left edge
    float y = 0.0f;       // the view's top edge
    float width = 0.0f;   // how wide the view is shown
    float height = 0.0f;  // how tall the view is shown
    float scale = 0.0f;   // how many window pixels each view pixel takes
};

// A rectangle in the view, in the view's own pixels.
struct Box {
    float x = 0.0f;  // its left edge
    float y = 0.0f;  // its top edge
    float w = 0.0f;  // its width
    float h = 0.0f;  // its height
};

// Fits the view to a window as large as it can be in whole steps, in the
// middle, with black bars at the edges to keep its shape. Only a window
// smaller than the view gets a step that isn't whole, to shrink it to fit.
ViewFit fitView(int32_t windowWidth, int32_t windowHeight);

// Turns a point in a window, in the window's pixels, into the view's own
// pixels, for the view fitted to the window as fit says. A window with no
// size puts every point off the view.
Vec2 toView(const ViewFit& fit, Vec2 point);

// Says whether a point is inside a box, its left and top edges included
// and its right and bottom edges not.
bool inside(const Box& box, Vec2 point);

// Returns where a card sits in the view, by its place: 0 for the left
// card, 1 for the middle and 2 for the right.
Box cardBox(int32_t place);

// Returns the place of the card a point in the view is on, or -1 if it's
// on none.
int32_t cardAt(Vec2 point);
