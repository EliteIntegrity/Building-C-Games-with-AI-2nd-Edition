// Our own tests of what Part 6's look check changed, drawn on the recording
// canvas: the title's frame, which lets the painting through, under its
// story, where the restored look had it, with Full Screen in it, with the
// rest, where there's one; and the settings' chosen pace, which reads as
// chosen, not as a button that can't be clicked.
#include <cstddef>   // std::size_t, for a button's place
#include <string>    // std::string, for labels and texts
#include <vector>    // std::vector, for buttons and calls
#include "doctest/doctest.h"
#include "screen/Device.h"
#include "screen/Pace.h"
#include "screen/Palette.h"
#include "screen/draw/Canvas.h"
#include "screen/run/EndScreens.h"
#include "screen/run/SettingsScreen.h"
#include "../../contracts/Chapter23Helpers.h"
#include "../../contracts/RecordingCanvas.h"

using namespace screen::run;
using screen::draw::Box;
using screen::draw::Call;
using screen::draw::CallKind;
using screen::draw::RecordingCanvas;

namespace
{

// Where the restored look had the title's story start, before Chapter 30
// raised it 14 units
constexpr int RESTORED_STORY_TOP = 240;

// The title, lit, as it draws itself on this device
RecordingCanvas litTitle(const TitleInfo& info)
{
    TitleScreen title;
    if (title.waiting(info))
    {
        title.key(info);
    }
    return drawnTitle(title, info);
}

// The title's frame: the one rounded box edged in bright brass, as a
// fight's end's frame is
Call frameOf(const RecordingCanvas& canvas)
{
    std::vector<Call> frames;
    for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
    {
        if (call.edge == screen::BRASS)
        {
            frames.push_back(call);
        }
    }
    REQUIRE(frames.size() == 1);
    return frames.front();
}

// The story's lines under the title's name, which start "Long ago"
std::vector<Call> storyOf(const RecordingCanvas& canvas)
{
    std::vector<Call> lines;
    bool started = false;
    for (const Call& call : canvas.callsOf(CallKind::Text))
    {
        started = started || call.text.rfind("Long ago", 0) == 0;
        if (started && call.color == screen::TEXT &&
            call.size == screen::draw::TextSize::Small)
        {
            lines.push_back(call);
        }
    }
    REQUIRE_FALSE(lines.empty());
    return lines;
}

// Whether the inner box is inside the outer one
bool inside(const Box& inner, const Box& outer)
{
    return inner.x >= outer.x && inner.y >= outer.y &&
           inner.x + inner.width <= outer.x + outer.width &&
           inner.y + inner.height <= outer.y + outer.height;
}

// The calls of this kind drawn inside this box
std::vector<Call> callsIn(const RecordingCanvas& canvas, CallKind kind,
                          const Box& box)
{
    std::vector<Call> found;
    for (const Call& call : canvas.callsOf(kind))
    {
        if (inside(call.box, box))
        {
            found.push_back(call);
        }
    }
    return found;
}

// Whether any of these calls is in this color
bool anyIn(const std::vector<Call>& calls, screen::draw::Color color)
{
    for (const Call& call : calls)
    {
        if (call.color == color)
        {
            return true;
        }
    }
    return false;
}

// The settings screen drawn at this pace, pointed at here, if anywhere
RecordingCanvas settingsAt(screen::Pace pace,
                           const screen::draw::Point* pointer = nullptr)
{
    SettingsScreen screen;
    screen.reset();
    if (pointer != nullptr)
    {
        screen.point(*pointer);
    }
    SettingsInfo info;
    info.settings.pace = pace;
    RecordingCanvas canvas;
    screen.draw(canvas, info);
    return canvas;
}

}

TEST_CASE("From Part 6's look check, the title's frame lets its painting "
          "through, under the story, where the restored look had it")
{
    for (const screen::Device& device :
         {screen::WINDOWS_DEVICE, screen::BROWSER_DEVICE})
    {
        CAPTURE(device.fullScreenKey);
        const TitleInfo info = titleOn(device);
        const RecordingCanvas canvas = litTitle(info);

        // The frame's fill is the end box's, at about half its darkness,
        // so the cave's shaft, its rope and its chalk marks show through
        const Call frame = frameOf(canvas);
        CHECK(frame.color.a >= 112);
        CHECK(frame.color.a <= 144);

        // The story starts where the restored look had it, and ends above
        // the frame, with room between
        const std::vector<Call> story = storyOf(canvas);
        CHECK(story.front().box.y == RESTORED_STORY_TOP);
        const Box& last = story.back().box;
        CHECK(last.y + last.height + 8 <= frame.box.y);

        // The saved run's line is drawn over the frame, inside its top
        // and foot, as its words are inside its sides
        const std::vector<Call> saved = canvas.callsWithText(info.saved);
        REQUIRE(saved.size() == 1);
        CHECK(saved[0].place > frame.place);
        CHECK(saved[0].box.y >= frame.box.y);
        CHECK(saved[0].box.y + saved[0].box.height <=
              frame.box.y + frame.box.height);
    }

    // On Windows, every button is where Chapter 30 put it
    const std::vector<Button> windows =
        TitleScreen::buttons(titleOn(screen::WINDOWS_DEVICE));
    const std::vector<Box> places = {
        {490, 400, 300, 56}, {490, 480, 300, 56}, {170, 400, 300, 56},
        {170, 480, 300, 56}, {810, 400, 300, 56}, {810, 480, 300, 56}};
    REQUIRE(windows.size() == places.size());
    for (std::size_t place = 0; place < places.size(); ++place)
    {
        CAPTURE(windows[place].label);
        CHECK(windows[place].area == places[place]);
    }
}

TEST_CASE("From Part 6's look check, every one of the title's buttons is "
          "in its frame, Full Screen with the rest, where there's one")
{
    for (const screen::Device& device :
         {screen::WINDOWS_DEVICE, screen::BROWSER_DEVICE})
    {
        CAPTURE(device.fullScreenKey);
        const TitleInfo info = titleOn(device);
        const Call frame = frameOf(litTitle(info));
        for (const Button& button : TitleScreen::buttons(info))
        {
            CAPTURE(button.label);
            CHECK(inside(button.area, frame.box));
        }
    }
}

TEST_CASE("From Part 6's look check, the chosen pace is lit, raised and "
          "edged in bright brass, and the other is an ordinary button")
{
    for (const screen::Pace pace : {screen::Pace::Normal, screen::Pace::Fast})
    {
        const bool fast = pace == screen::Pace::Fast;
        CAPTURE(fast);
        SettingsInfo info;
        info.settings.pace = pace;
        const std::vector<Button> buttons = SettingsScreen::buttons(info);
        REQUIRE(buttons.size() == 8);
        const Box chosen = buttons[fast ? 5 : 4].area;
        const Box other = buttons[fast ? 4 : 5].area;
        const RecordingCanvas canvas = settingsAt(pace);

        // The chosen one: its leather lit, as the lamp lights it, never
        // the spent leather of a button that can't be clicked, with a
        // bright brass edge, and its words in the lamp's light
        const std::vector<Call> fills =
            callsIn(canvas, CallKind::FillBox, chosen);
        CHECK(anyIn(fills, screen::LEATHER_LIT));
        CHECK_FALSE(anyIn(fills, screen::LEATHER_SPENT));
        CHECK(anyIn(callsIn(canvas, CallKind::OutlineBox, chosen),
                    screen::BRASS_BRIGHT));
        const std::vector<Call> words = canvas.callsWithText(
            fast ? PACE_FAST : PACE_NORMAL);
        REQUIRE(words.size() == 1);
        CHECK(words[0].color == screen::LIGHT);

        // The other: raised leather with a brass edge, as every button
        // that can be clicked is, unlit while nothing points at it
        const std::vector<Call> otherFills =
            callsIn(canvas, CallKind::FillBox, other);
        CHECK(anyIn(otherFills, screen::LEATHER_UPPER));
        CHECK_FALSE(anyIn(otherFills, screen::LEATHER_LIT));
        CHECK(anyIn(callsIn(canvas, CallKind::OutlineBox, other),
                    screen::BRASS));
        const std::vector<Call> otherWords = canvas.callsWithText(
            fast ? PACE_NORMAL : PACE_FAST);
        REQUIRE(otherWords.size() == 1);
        CHECK(otherWords[0].color == screen::TEXT);

        // Pointing at the chosen one changes nothing, since it can't be
        // clicked
        const screen::draw::Point middle = middleOf(chosen);
        const RecordingCanvas pointed = settingsAt(pace, &middle);
        CHECK(firstDifference(pointed, canvas) == "");
    }
}
