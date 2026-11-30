// How the fight screen hands the card table its fight, its clicks and the
// time, as FightScreen.h says.
#include "FightScreen.h"
#include <chrono>    // std::chrono::steady_clock, for the table's times
#include <utility>   // std::move, to hand the table its leaving label
#include <SDL3/SDL.h>
#include "DebugDraw.h"

namespace screen::debug
{

namespace
{

// The time now, in milliseconds, by a clock that never goes back, for the
// card table to play its events out by
table::Ms now()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch())
        .count();
}

// What the card table asks, as the fight screen asks it
FightScreen::Asked askedOf(const table::CardTable::Asked& asked)
{
    using Table = table::CardTable::Asked::Kind;
    using Kind = FightScreen::Asked::Kind;
    switch (asked.kind)
    {
    case Table::Choose:
        return FightScreen::Asked{Kind::Choose, asked.choice};
    case Table::OpenLog:
        return FightScreen::Asked{Kind::OpenLog};
    case Table::Leave:
        return FightScreen::Asked{Kind::Leave};
    case Table::TakeBack:
        return FightScreen::Asked{Kind::TakeBack};
    case Table::Nothing:
        break;
    }
    return FightScreen::Asked{};
}

}

FightScreen::FightScreen(const rules::Catalog& catalog, std::string leave)
    : table_(catalog, std::move(leave))
{
}

void FightScreen::reset()
{
    table_.reset();
}

void FightScreen::setCave(std::string picture)
{
    table_.setCave(std::move(picture));
}

void FightScreen::setPace(Pace pace)
{
    table_.setPace(pace);
}

void FightScreen::dropPress()
{
    table_.dropPress();
}

bool FightScreen::closePile()
{
    return table_.closePile();
}

FightScreen::Asked FightScreen::handle(const SDL_Event& event,
                                       const rules::Fight& fight)
{
    switch (event.type)
    {
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event.button.button == SDL_BUTTON_LEFT)
        {
            press(pointAt(event.button.x, event.button.y), fight);
        }
        return Asked{};
    case SDL_EVENT_MOUSE_BUTTON_UP:
    {
        if (event.button.button != SDL_BUTTON_LEFT)
        {
            return Asked{};
        }
        return release(pointAt(event.button.x, event.button.y), fight);
    }
    case SDL_EVENT_MOUSE_MOTION:
        table_.point(pointAt(event.motion.x, event.motion.y), fight, now());
        return Asked{};
    case SDL_EVENT_KEY_DOWN:
        // Ctrl+Z takes the last card back, as Undo does
        if (event.key.key == SDLK_Z && (event.key.mod & SDL_KMOD_CTRL) != 0 &&
            !event.key.repeat)
        {
            return askedOf(table_.takeBack(fight, now()));
        }
        return Asked{};
    default:
        return Asked{};
    }
}

void FightScreen::press(draw::Point point, const rules::Fight& fight)
{
    table_.press(point, fight, now());
}

FightScreen::Asked FightScreen::release(draw::Point point,
                                        const rules::Fight& fight)
{
    return askedOf(table_.release(point, fight, now()));
}

void FightScreen::leave()
{
    table_.leave();
}

void FightScreen::cancelPress()
{
    table_.cancelPress();
}

void FightScreen::draw(draw::Canvas& canvas, const rules::Fight& fight,
                       const std::string& note) const
{
    table_.draw(canvas, fight, note, now());
}

void FightScreen::playThrough(sound::Sound& sound)
{
    table_.playThrough(sound);
}

void FightScreen::keepJournal(const words::Journal& journal)
{
    table_.keepJournal(journal);
}

int FightScreen::shownLight() const
{
    return table_.shownLight();
}

void FightScreen::playOn(const rules::Fight& fight)
{
    table_.update(fight, now());
}

}
