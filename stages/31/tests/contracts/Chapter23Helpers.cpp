// The helpers for Chapter 23's tests, as Chapter23Helpers.h gives them.
#include "Chapter23Helpers.h"
#include <algorithm>   // std::find and std::max, for texts and calls
#include <cstddef>     // std::size_t, for places among the calls
#include "DataHelpers.h"
#include "TestHelpers.h"

using namespace screen;
using namespace screen::draw;
using screen::run::Asked;
using screen::run::TitleInfo;
using screen::run::TitleScreen;
using screen::table::CardTable;
using screen::table::Tip;

Point middleOf(const Box& box)
{
    return Point{box.x + box.width / 2, box.y + box.height / 2};
}

bool has(const std::vector<std::string>& texts, const std::string& text)
{
    return std::find(texts.begin(), texts.end(), text) != texts.end();
}

TitleInfo titleOn(const Device& device)
{
    TitleInfo info;
    info.canCarryOn = true;
    info.saved = "Level 4, the upper caves: 38 of 50 health, 20 silver";
    info.device = device;
    return info;
}

RecordingCanvas drawnTitle(const TitleScreen& title, const TitleInfo& info)
{
    RecordingCanvas canvas;
    title.draw(canvas, info);
    return canvas;
}

Asked tap(TitleScreen& title, const TitleInfo& info, Point point)
{
    title.press(point, info);
    const Asked asked = title.release(point, info);
    title.leave();
    return asked;
}

Point titleButton(const TitleInfo& info, const std::string& label)
{
    for (const run::Button& button : TitleScreen::buttons(info))
    {
        if (button.label == label)
        {
            return middleOf(button.area);
        }
    }
    FAIL_CHECK("The title has no button " << label);
    return Point{};
}

bool inTheDark(const RecordingCanvas& canvas)
{
    const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
    bool dark = !lights.empty();
    for (const Call& light : lights)
    {
        dark = dark && light.light == 0;
    }
    return dark;
}

bool lit(const RecordingCanvas& canvas)
{
    const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
    bool bright = !lights.empty();
    for (const Call& light : lights)
    {
        bright = bright && light.light > 0;
    }
    return bright;
}

rules::Fight crawlerFight()
{
    return rules::Fight(realData().catalog,
                        setupWith({"pick_swing", "pick_swing", "brace",
                                   "brace", "brace"},
                                  {"pale_crawler"}));
}

Point explainedAt(const rules::Fight& fight, Tip::Kind kind)
{
    CardTable table(realData().catalog);
    table.reset();
    for (int y = 4; y < SCREEN_HEIGHT; y += 8)
    {
        for (int x = 4; x < SCREEN_WIDTH; x += 8)
        {
            table.point(Point{x, y}, fight, START);
            const Tip tip = table.tipShown(fight, START);
            if (tip.kind == kind)
            {
                return middleOf(tip.box);
            }
        }
    }
    FAIL_CHECK("Pointing explains nothing of that kind on the table");
    return Point{};
}

Point cardAt(CardTable& table, const rules::Fight& fight,
             const std::string& name)
{
    const RecordingCanvas canvas = drawnTable(table, fight);
    const std::vector<Call> calls = canvas.callsWithText(name);
    REQUIRE_FALSE(calls.empty());
    return middleOf(calls[0].box);
}

RecordingCanvas drawnTable(CardTable& table, const rules::Fight& fight,
                           screen::table::Ms now)
{
    RecordingCanvas canvas;
    table.draw(canvas, fight, "", now);
    return canvas;
}

std::vector<std::string> added(const RecordingCanvas& with,
                               const RecordingCanvas& without)
{
    std::vector<std::string> left = without.texts();
    std::vector<std::string> more;
    for (const std::string& text : with.texts())
    {
        const auto at = std::find(left.begin(), left.end(), text);
        if (at == left.end())
        {
            more.push_back(text);
        }
        else
        {
            left.erase(at);
        }
    }
    return more;
}

std::string firstDifference(const RecordingCanvas& one,
                            const RecordingCanvas& other)
{
    const std::vector<Call>& a = one.calls();
    const std::vector<Call>& b = other.calls();
    const std::size_t most = std::max(a.size(), b.size());
    for (std::size_t place = 0; place < most; ++place)
    {
        if (place >= a.size() || place >= b.size() || !(a[place] == b[place]))
        {
            return "at " + std::to_string(place) + ": " +
                   (place < a.size() ? callText(a[place]) : "nothing") +
                   " against " +
                   (place < b.size() ? callText(b[place]) : "nothing");
        }
    }
    return "";
}
