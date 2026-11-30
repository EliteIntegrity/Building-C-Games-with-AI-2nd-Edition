// Our own tests of the pointer, platform/Pointer.h, from Part 4's review: a
// finger's release is held back until SDL says whether the finger lifted or
// its touch was called off, as SDL's browser port says it, so a touch the
// browser calls off clicks nothing, and a mouse's release is never held.
#include <vector>      // std::vector, for what each event becomes
#include "doctest/doctest.h"
#include "platform/Pointer.h"

using platform::PointerStep;
using platform::TouchRelease;

namespace
{

// A press or a release of the left button, by a finger's mouse, as SDL
// makes one of a finger, or by the mouse, at a point
SDL_Event button(bool down, bool finger, float x = 640, float y = 360)
{
    SDL_Event event{};
    event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.which = finger ? SDL_TOUCH_MOUSEID : 0;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.down = down;
    event.button.x = x;
    event.button.y = y;
    return event;
}

// SDL's word that a finger lifted, or that its touch was called off
SDL_Event finger(bool calledOff)
{
    SDL_Event event{};
    event.type = calledOff ? SDL_EVENT_FINGER_CANCELED : SDL_EVENT_FINGER_UP;
    event.tfinger.fingerID = 1;
    return event;
}

// A key pressed, which has nothing to do with the pointer
SDL_Event key()
{
    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.key = SDLK_SPACE;
    return event;
}

// Whether a step hands on an event of this type, without calling off
bool hands(const PointerStep& step, SDL_EventType type)
{
    return !step.cancels && step.event.type == static_cast<Uint32>(type);
}

}

TEST_CASE("A finger's release is held back until SDL says the finger "
          "lifted, and then handed on, before SDL's word")
{
    TouchRelease touch;
    std::vector<PointerStep> steps = touch.take(button(true, true));
    REQUIRE(steps.size() == 1);
    CHECK(hands(steps[0], SDL_EVENT_MOUSE_BUTTON_DOWN));

    CHECK(touch.take(button(false, true, 1180, 480)).empty());
    steps = touch.take(finger(false));
    REQUIRE(steps.size() == 2);
    CHECK(hands(steps[0], SDL_EVENT_MOUSE_BUTTON_UP));
    CHECK(steps[0].event.button.x == 1180);
    CHECK(hands(steps[1], SDL_EVENT_FINGER_UP));
    CHECK(touch.beforeFrame().empty());
}

TEST_CASE("A finger's touch called off hands on no release, but calls the "
          "press off, as a browser's pointercancel does")
{
    TouchRelease touch;
    touch.take(button(true, true));
    CHECK(touch.take(button(false, true)).empty());
    const std::vector<PointerStep> steps = touch.take(finger(true));
    REQUIRE(steps.size() == 2);
    CHECK(steps[0].cancels);
    CHECK(hands(steps[1], SDL_EVENT_FINGER_CANCELED));
    CHECK(touch.beforeFrame().empty());
}

TEST_CASE("A mouse's release is handed on at once, and so is every other "
          "event")
{
    TouchRelease touch;
    std::vector<PointerStep> steps = touch.take(button(false, false));
    REQUIRE(steps.size() == 1);
    CHECK(hands(steps[0], SDL_EVENT_MOUSE_BUTTON_UP));
    steps = touch.take(key());
    REQUIRE(steps.size() == 1);
    CHECK(hands(steps[0], SDL_EVENT_KEY_DOWN));
    steps = touch.take(finger(true));
    REQUIRE(steps.size() == 1);
    CHECK(hands(steps[0], SDL_EVENT_FINGER_CANCELED));
}

TEST_CASE("A finger's release held when anything else comes first, or when "
          "a frame is drawn, is handed on as it came")
{
    TouchRelease touch;
    touch.take(button(false, true));
    std::vector<PointerStep> steps = touch.take(key());
    REQUIRE(steps.size() == 2);
    CHECK(hands(steps[0], SDL_EVENT_MOUSE_BUTTON_UP));
    CHECK(hands(steps[1], SDL_EVENT_KEY_DOWN));

    touch.take(button(false, true));
    steps = touch.beforeFrame();
    REQUIRE(steps.size() == 1);
    CHECK(hands(steps[0], SDL_EVENT_MOUSE_BUTTON_UP));
    CHECK(touch.beforeFrame().empty());
}
