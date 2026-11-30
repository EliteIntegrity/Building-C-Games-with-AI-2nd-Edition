// The helpers for Chapter 23's tests of what the browser changes: the title
// on a device, the card table's fight, and what each draws.
#pragma once
#include <string>    // std::string, for texts and labels
#include <vector>    // std::vector, for texts
#include "doctest/doctest.h"
#include "RecordingCanvas.h"
#include "rules/Fight.h"
#include "screen/Device.h"
#include "screen/run/EndScreens.h"
#include "screen/table/CardTable.h"

// The helpers for Chapter 23's tests. The screens' buttons and what the
// card table explains are found where they're drawn, or by pointing, so
// the tests don't hold the screens to a layout

// A time for the card table's tests to start at
constexpr screen::table::Ms START = 1000;

// The middle of a box
screen::draw::Point middleOf(const screen::draw::Box& box);

// Whether this text is among these
bool has(const std::vector<std::string>& texts, const std::string& text);

// The title's info on this device, with a run to carry on
screen::run::TitleInfo titleOn(const screen::Device& device);

// The title as it draws itself now, on a fresh recording canvas
screen::draw::RecordingCanvas drawnTitle(
    const screen::run::TitleScreen& title,
    const screen::run::TitleInfo& info);

// What a tap asks: a press and its release at one point, with nothing
// pointed at first, as a finger makes them, and the finger lifting after
screen::run::Asked tap(screen::run::TitleScreen& title,
                       const screen::run::TitleInfo& info,
                       screen::draw::Point point);

// The middle of the title's button with this label, once it's lit, which
// fails the test if it has none
screen::draw::Point titleButton(const screen::run::TitleInfo& info,
                                const std::string& label);

// Whether this canvas was lit in the Dark: only at 0, once at least
bool inTheDark(const screen::draw::RecordingCanvas& canvas);

// Whether this canvas was lit: at more than 0 each time, once at least
bool lit(const screen::draw::RecordingCanvas& canvas);

// A fight against the Pale Crawler, with two Pick Swings and three Braces
// in the hand, in that order, from the real data, whose catalog it uses
rules::Fight crawlerFight();

// The middle of the box of the first thing on the table, row by row, that
// pointing at explains as a tip of this kind, found by pointing everywhere
// on a fresh table, which fails the test if nothing does
screen::draw::Point explainedAt(const rules::Fight& fight,
                                screen::table::Tip::Kind kind);

// The middle of the first card in the hand drawn with this name
screen::draw::Point cardAt(screen::table::CardTable& table,
                           const rules::Fight& fight,
                           const std::string& name);

// The table drawn at this time, with no note, on a fresh recording canvas
screen::draw::RecordingCanvas drawnTable(screen::table::CardTable& table,
                                         const rules::Fight& fight,
                                         screen::table::Ms now = START);

// The texts drawn on one canvas that the other didn't draw, as often as it
// drew them more
std::vector<std::string> added(const screen::draw::RecordingCanvas& with,
                               const screen::draw::RecordingCanvas& without);

// Where two canvases' calls first differ, so a failed check is short to
// read: "" if they drew just the same, or the place and each one's call
// there, as callText() writes it, or "nothing" past one's last
std::string firstDifference(const screen::draw::RecordingCanvas& one,
                            const screen::draw::RecordingCanvas& other);
