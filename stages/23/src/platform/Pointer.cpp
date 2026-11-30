// How the platform tells that the pointer has left, as Pointer.h says.
#include "Pointer.h"

namespace platform
{

bool pointerLeaves(const SDL_Event& event)
{
    // SDL names a finger's mouse SDL_TOUCH_MOUSEID
    return event.type == SDL_EVENT_WINDOW_MOUSE_LEAVE ||
           (event.type == SDL_EVENT_MOUSE_BUTTON_UP &&
            event.button.which == SDL_TOUCH_MOUSEID);
}

}
