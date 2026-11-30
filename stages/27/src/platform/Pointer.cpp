// How the platform tells that the pointer has left, and from Part 4's
// review, a finger's release from its touch being called off, as Pointer.h
// says.
#include "Pointer.h"

namespace platform
{

namespace
{

// Whether this event is the release of the press SDL made of a finger,
// which SDL names SDL_TOUCH_MOUSEID
bool fingerReleases(const SDL_Event& event)
{
    return event.type == SDL_EVENT_MOUSE_BUTTON_UP &&
           event.button.which == SDL_TOUCH_MOUSEID;
}

}

bool pointerLeaves(const SDL_Event& event)
{
    return event.type == SDL_EVENT_WINDOW_MOUSE_LEAVE ||
           fingerReleases(event);
}

std::vector<PointerStep> TouchRelease::take(const SDL_Event& event)
{
    std::vector<PointerStep> steps;
    if (held_.has_value())
    {
        // SDL says which it was just after the release, so the first event
        // after it is the finger lifting or its touch called off, and
        // anything else hands the release on as it came
        const bool calledOff = event.type == SDL_EVENT_FINGER_CANCELED;
        steps.push_back(PointerStep{*held_, calledOff});
        held_.reset();
    }
    if (fingerReleases(event))
    {
        held_ = event;
        return steps;
    }
    steps.push_back(PointerStep{event, false});
    return steps;
}

std::vector<PointerStep> TouchRelease::beforeFrame()
{
    std::vector<PointerStep> steps;
    if (held_.has_value())
    {
        steps.push_back(PointerStep{*held_, false});
        held_.reset();
    }
    return steps;
}

}
