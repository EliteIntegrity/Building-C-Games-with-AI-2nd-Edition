// The book's fronts of its title, its card table and its dev screen, made
// from ours, as ScreenHelpers.h says.
#include "ScreenHelpers.h"
#include <utility>   // std::move, for the dev screen's text
#include "doctest/doctest.h"
#include "../contracts/DataHelpers.h"
#include "rules/Describe.h"
#include "sound/Mood.h"

using screen::draw::Call;
using screen::draw::CallKind;
using screen::draw::Point;
using screen::draw::RecordingCanvas;
using screen::run::Asked;

KeyPress keyPress(Key key)
{
    KeyPress press;
    press.key = key;
    return press;
}

TitleFront::TitleFront(bool canCarryOn, const std::string& saved,
                       MemorySettings& settings, sound::Sound& sound,
                       const screen::Device& device)
    : settings_(settings)
{
    title_.playThrough(sound);
    info_.canCarryOn = canCarryOn;
    info_.saved = saved;
    info_.device = device;
}

void TitleFront::draw(screen::draw::Canvas& canvas) const
{
    title_.draw(canvas, info_);
}

void TitleFront::press(Point point)
{
    title_.press(point, info_);
}

void TitleFront::release(Point point)
{
    act(title_.release(point, info_));
}

void TitleFront::move(Point point)
{
    title_.point(point);
}

void TitleFront::leave()
{
    title_.leave();
}

void TitleFront::key(const KeyPress& press)
{
    act(press.key == Key::Escape ? title_.escape(info_) : title_.key(info_));
}

void TitleFront::update(int)
{
}

int TitleFront::light() const
{
    RecordingCanvas canvas;
    draw(canvas);
    const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
    return lights.empty() ? -1 : lights.back().light;
}

bool TitleFront::finished() const
{
    return finished_;
}

void TitleFront::act(const Asked& asked)
{
    switch (asked.kind)
    {
    case Asked::Kind::NewRun:
    case Asked::Kind::CarryOn:
    case Asked::Kind::Practice:
    case Asked::Kind::Quit:
        finished_ = true;
        break;
    case Asked::Kind::FullScreen:
        settings_.filling = !settings_.filling;
        break;
    default:
        break;
    }
}

TableFront::TableFront(const rules::Catalog& catalog, rules::Fight& fight,
                       sound::Sound& sound)
    : table_(catalog), fight_(fight)
{
    table_.playThrough(sound);
}

void TableFront::settle()
{
    table_.reset();
    table_.update(fight_, now_);
}

void TableFront::draw(screen::draw::Canvas& canvas)
{
    table_.draw(canvas, fight_, "", now_);
}

void TableFront::press(Point point)
{
    table_.press(point, fight_, now_);
}

void TableFront::release(Point point)
{
    const screen::table::CardTable::Asked asked =
        table_.release(point, fight_, now_);
    if (asked.kind == screen::table::CardTable::Asked::Kind::Choose)
    {
        fight_.apply(asked.choice);
    }
}

void TableFront::move(Point point)
{
    table_.point(point, fight_, now_);
}

void TableFront::leave()
{
    table_.leave();
}

void TableFront::update(int milliseconds)
{
    now_ += milliseconds;
}

DevFront::DevFront(const rules::Catalog& catalog, const rules::Fight& fight,
                   sound::Sound& sound, std::function<std::string()> text)
    : dev_(catalog, rules::eventLine), fight_(fight), text_(std::move(text))
{
    dev_.playThrough(sound);
}

void DevFront::draw(screen::draw::Canvas& canvas)
{
    if (opened_)
    {
        dev_.refresh(canvas, fight_);
    }
    else
    {
        dev_.open(canvas, fight_);
        opened_ = true;
    }
    const std::string start = text_();
    dev_.draw(canvas, fight_, start, "");
    drawn_.clear();
    dev_.draw(drawn_, fight_, start, "");
}

void DevFront::click(Point point)
{
    for (const Call& call : drawn_.callsAt(point))
    {
        if (call.kind == CallKind::Text)
        {
            FAIL_CHECK("A test can't click our dev screen, so not on "
                       << call.text << ", as ScreenHelpers.h says");
            return;
        }
    }
}

void click(DevFront& dev, Point point)
{
    dev.click(point);
}

void settle(TableFront& table)
{
    table.settle();
}

void redraw(TableFront& table, RecordingCanvas& canvas)
{
    canvas.clear();
    table.draw(canvas);
}

void click(TableFront& table, Point point)
{
    table.press(point);
    table.release(point);
}

void click(TitleFront& title, Point point)
{
    title.press(point);
    title.release(point);
}

bool shows(const RecordingCanvas& canvas, const std::string& text)
{
    return !canvas.callsWithText(text).empty();
}

Point middleOf(const RecordingCanvas& canvas, const std::string& text)
{
    const std::vector<Call> calls = canvas.callsWithText(text);
    if (calls.empty())
    {
        FAIL_CHECK("Nothing drawn says " << text);
        return Point{};
    }
    const screen::draw::Box& box = calls[0].box;
    return Point{box.x + box.width / 2, box.y + box.height / 2};
}

bool says(const RecordingCanvas& canvas, const std::string& words)
{
    std::string said;
    for (const std::string& text : canvas.texts())
    {
        said += (said.empty() ? "" : " ") + text;
    }
    return said.find(words) != std::string::npos;
}

rules::Catalog tableCatalog()
{
    return realData().catalog;
}

std::vector<int> lightsTold(const sound::RecordingSound& sound)
{
    std::vector<int> lights;
    for (const sound::Mood& mood : sound.moods())
    {
        int made = -1;
        for (int light = sound::MAX_MOOD_LIGHT; light >= 0; --light)
        {
            if (sound::moodAt(mood.place, light) == mood)
            {
                made = light;
            }
        }
        lights.push_back(made);
    }
    return lights;
}
