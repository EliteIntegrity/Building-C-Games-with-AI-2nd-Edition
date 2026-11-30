// Where the look's words go, and how they're broken into lines to fit
// there, measured in the game's own font. It uses no SDL, so the test of
// the words can check that every word the look draws fits its place.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "flow/layout.h"
#include "flow/save.h"

// The look's own names for its words' places, kept apart from every other
// part's, since they're in no part's front.
namespace fit {

// A banner across the middle of the view: twice the font's size, the room
// it leaves at each side, how far apart its lines are, and the most lines
// it may take.
inline constexpr float kBannerScale = 2.0f;
inline constexpr float kBannerMargin = 8.0f;
inline constexpr float kBannerWidth = kViewWidth - 2.0f * kBannerMargin;
inline constexpr float kBannerLineGap = 20.0f;
inline constexpr int kBannerLines = 2;

// Any line across the view, such as the title's, and the room it leaves
// at each side.
inline constexpr float kLineWidth = kViewWidth - 2.0f * kBannerMargin;

// The heading over the cards, at three times the font's size.
inline constexpr float kHeadingScale = 3.0f;

// The time at the top of the view, at twice the font's size, and the room
// beside it for the health's and the level's counts, which start after
// their bars and must end before the time begins.
inline constexpr float kClockScale = 2.0f;
inline constexpr float kHudBarX = 22.0f;
inline constexpr float kHudBarWidth = 90.0f;
inline constexpr float kHudCountX = kHudBarX + kHudBarWidth + 6.0f;
inline constexpr float kHudCountWidth = kViewWidth / 2.0f - 40.0f -
                                        kHudCountX;

// The title's column, in the middle of the view, which every line of the
// title stands inside: as wide as its widest line on how to play.
inline constexpr float kTitleWidth = 360.0f;

// The title's lines on the last session's crash log: where the first one
// stands, from the view's top, below the best time's line and above the
// caver, and how far apart they are, as a sentence's lines on a card; and
// where its version stands, small in its bottom right corner: its right
// edge, its top, and the most room it may take.
inline constexpr float kCrashToldY = 132.0f;
inline constexpr float kCrashLineGap = 10.0f;
inline constexpr float kVersionRight = kViewWidth - kBannerMargin;
inline constexpr float kVersionY = kViewHeight - 13.0f;
inline constexpr float kVersionWidth = 120.0f;

// The choice of upgrades: where "Level up" and "Choose one" stand above
// the cards, "Your upgrades" below them, over the upgrades taken so far,
// and the line on how to choose, from the view's top. The cards' own place
// is cardBox's, in flow/layout.h.
inline constexpr float kCardsHeadingY = 36.0f;
inline constexpr float kChooseOneY = 64.0f;
inline constexpr float kCardsTakenY = 240.0f;
inline constexpr float kHowToChooseY = 318.0f;

// A card's words: how far they stand in from its sides, how far apart the
// lines of its sentence are, and the most lines its sentence may take.
inline constexpr float kCardInset = 10.0f;
inline constexpr float kCardLineGap = 10.0f;
inline constexpr int kCardLines = 2;

// Where a card's name, its sentence's first line, what its number
// measures and that number now and once taken stand, from its top, and its
// row of pips, from its foot.
inline constexpr float kCardNameTop = 62.0f;
inline constexpr float kCardTextTop = 82.0f;
inline constexpr float kCardMeasureTop = 107.0f;
inline constexpr float kCardChangeTop = 117.0f;
inline constexpr float kCardPipsUp = 18.0f;

// A list of the upgrades taken so far, in columns, each row an icon, its
// name after it and its levels at the column's end: where its first row's
// top is and its left column starts, how many columns there are, how wide
// each is, and how far apart they and the rows are. Each fills its rows
// from the left, a row at a time.
struct TakenList {
    float top = 0.0f;     // the first row's top
    float left = 0.0f;    // where the left column starts
    int columns = 1;      // how many columns there are
    float width = 0.0f;   // how wide each column is
    float gap = 0.0f;     // how far apart the columns are
    float rowGap = 0.0f;  // how far apart the rows' tops are
};

// How far a name in a list of the upgrades taken stands from its icon's
// left.
inline constexpr float kTakenNameX = 22.0f;

// The upgrades taken, on the pause screen, in two columns, and below them
// the line on how to go on.
inline constexpr TakenList kPauseTaken{102.0f, 120.0f, 2, 190.0f, 20.0f,
                                       22.0f};
inline constexpr float kPauseKeysY = 296.0f;

// The upgrades taken, on the choice of upgrades, in four columns as wide
// as the row of cards above them, beneath "Your upgrades".
inline constexpr TakenList kCardsTaken{252.0f, 64.0f, 4, 116.0f, 16.0f,
                                       18.0f};

// The tally at a run's end: its names start this far left of the view's
// middle, and its numbers end as far right of it.
inline constexpr float kTallyHalf = 80.0f;

// The run's end, from the view's top: where its heading, at twice the
// font's size, and the line of how long the caver lasted stand; where the
// tally's first row stands, how far apart its rows are, and how much more
// room stands before the best time, or "A new best!", and the runs won.
inline constexpr float kEndHeadingY = 24.0f;
inline constexpr float kEndLastedY = 50.0f;
inline constexpr float kTallyY = 74.0f;
inline constexpr float kTallyGap = 13.0f;
inline constexpr float kBestGap = 6.0f;

// The upgrades taken, at the run's end, under the runs won, in the four
// columns they take beneath the cards.
inline constexpr TakenList kEndTaken{172.0f, kCardsTaken.left,
                                     kCardsTaken.columns, kCardsTaken.width,
                                     kCardsTaken.gap, kCardsTaken.rowGap};

// Where the caver lies at the run's end, from the view's top, once the
// view has drifted up as the results come, below every line of them; how
// far round its middle the scene there reaches, the fallen caver's helmet
// and the eyes round it among it; and where the line on how to go again
// stands, below the scene.
inline constexpr float kEndCaverY = 272.0f;
inline constexpr float kEndScene = 47.0f;
inline constexpr float kGoAgainY = 320.0f;

// Where the note at the foot of the view stands, from the view's top.
inline constexpr float kNoteY = kViewHeight - 20.0f;

// The dev screen's panel, and how far its words stand in from its sides.
inline constexpr float kPanelX = 96.0f;
inline constexpr float kPanelY = 56.0f;
inline constexpr float kPanelWidth = 448.0f;
inline constexpr float kPanelHeight = 248.0f;
inline constexpr float kPanelInset = 12.0f;

// Returns how wide a line of words is in the font at a scale, in the
// view's pixels.
float widthOf(std::string_view words, float scale = 1.0f);

// Breaks words into lines no wider than a width at a scale, at their
// spaces, starting a new line after each sentence too when breakSentences
// is true and the words don't fit on one line. A word wider than the width
// gets a line of its own.
std::vector<std::string> wrap(std::string_view words, float width,
                              float scale = 1.0f,
                              bool breakSentences = false);

// Writes a time in whole seconds as minutes and seconds, such as 4:07.
std::string minutesText(int32_t seconds);

// Returns the line a card writes of its number now and what it will be if
// the card is taken, such as "12 > 15.6".
std::string changeText(std::string_view now, std::string_view next);

// Returns the title's line of the best time and the runs won, from the
// save, such as "Best time 4:07   Runs won 2".
std::string bestLine(const Save& save);

// Returns the title's line of the game's version, such as "Version 0.6.0".
std::string versionLine();

// Returns the title's two lines on the last session's crash log, from
// where it is now, such as %APPDATA%/Wickstand/Wickstand/crash-1.txt: a
// sentence to a line, with the place after the second's words, each no
// wider than a width, and never more than two. A place too wide for its
// line keeps its start and its file's name, with "..." in its middle, and
// any character the font has no letter for, such as a letter beyond
// ASCII, is shown as "?". SDL's log names the place in full.
std::vector<std::string> crashLines(std::string_view where,
                                    float width = kTitleWidth);

} // namespace fit
