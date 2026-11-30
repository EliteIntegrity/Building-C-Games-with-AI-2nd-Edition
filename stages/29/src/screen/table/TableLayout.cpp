// Where the card table's enemies and statuses go, as TableLayout.h says,
// and from the look survey's Job 2, what's under each figure's feet, and
// from playtest 11, a fight's end's box. Where the hand's cards go is in
// TableFan.cpp.
#include "TableLayout.h"
#include <algorithm>   // std::min, std::max and std::clamp, for boxes
#include <cstdlib>     // std::abs, for how far a press has moved
#include "CreatureSizes.h"
#include "screen/PartText.h"

namespace screen::table
{

namespace
{

// From Part 5's review: where the rows of a next move's plate go, under its
// top: its caption's, its kind's, and the first of its parts' lines, and
// how far its foot is under its last row
struct PlateRows
{
    int caption = 0;
    int captionHeight = 0;
    int intention = 0;
    int intentionHeight = 0;
    int parts = 0;
};
constexpr PlateRows PLATE_ROWS = {3, 18, 21, 30, 52};
constexpr int PLATE_FOOT = 4;

// From the look survey's Job 2: what goes over the head of a row's tallest
// creature, from its head up: the gap over it, the row where "Arrived"
// goes, the gap over that, the name, and the room over the name, where the
// tail of the next move's plate reaches down toward it
constexpr int HEAD_GAP = 4;
constexpr int TAB_HEIGHT = 22;
constexpr int TAB_GAP = 2;
constexpr int NAME_HEIGHT = 26;
constexpr int TAIL_ROOM = 12;

// From the look survey's Job 2: how wide the words of a next move's kind
// are at the most, in Medium text, as "Attack 12" is; how much narrower
// than its place a plate's text is at the most; and how wide what's under
// an enemy's feet is at the most, and how much narrower than its place
constexpr int WORDS_WIDTH = 9 * draw::fontSize(draw::TextSize::Medium) * 3 / 5;
constexpr int PLATE_MARGIN = 2 * PLATE_SIDE + 4;
constexpr int FEET_WIDTH = 232;
constexpr int FEET_MARGIN = 8;

// From the look survey's Job 2: how wide the Guard's shield and the gap
// after it are, before its words, and each of their characters, in Small
// text; the characters of "Guard 99", which the caver's Guard has room
// for; and the gap between the Guard and the first chip
constexpr int GUARD_ICON = 24;
constexpr int SMALL_CHARACTER = draw::fontSize(draw::TextSize::Small) * 3 / 5;
constexpr int HERO_GUARD_CHARACTERS = 8;
constexpr int GUARD_GAP = 6;

// The space between a chip and the next
constexpr int CHIP_GAP = 4;

// The number this many thousandths of the way from one to another
int stepTo(int from, int to, int thousandths)
{
    return from + (to - from) * thousandths / 1000;
}

// From Part 5's review: how deep a next move's plate is, from its top, with
// this many lines under its kind
int plateDepth(int rows)
{
    return rows > 0 ? PLATE_ROWS.parts + rows * PART_ROW + PLATE_FOOT
                    : PLATE_ROWS.intention + PLATE_ROWS.intentionHeight +
                          PLATE_FOOT;
}

// How many characters the text has, each a whole UTF-8 character
int charactersIn(const std::string& text)
{
    int count = 0;
    for (const char c : text)
    {
        count += (static_cast<unsigned char>(c) & 0xC0) != 0x80 ? 1 : 0;
    }
    return count;
}

// The boxes of chips this wide, from this point, in rows no wider than
// this, but for a chip too wide for a row, which has one of its own
std::vector<draw::Box> flowed(const std::vector<int>& widths, draw::Point at,
                              int width)
{
    std::vector<draw::Box> boxes;
    int x = at.x;
    int y = at.y;
    for (const int wide : widths)
    {
        if (x > at.x && x + wide > at.x + width)
        {
            x = at.x;
            y += CHIP_HEIGHT + CHIP_GAP;
        }
        boxes.push_back({x, y, wide, CHIP_HEIGHT});
        x += wide + CHIP_GAP + 4;
    }
    return boxes;
}

// From Part 5's review: the chips there's room for, in rows this wide, from
// where the statuses start under these feet, their feet no lower than
// this: all of them, or as many as leave room for the chip saying how many
// more there are, after them
void fitChips(UnderFeet& feet, const std::vector<Chip>& chips, int width,
              int lowest)
{
    if (chips.empty() || chips.back().box.y + CHIP_HEIGHT <= lowest)
    {
        feet.chips = chips;
        return;
    }
    for (std::size_t kept = chips.size(); kept-- > 0;)
    {
        std::vector<int> widths;
        for (std::size_t chip = 0; chip < kept; ++chip)
        {
            widths.push_back(chips[chip].box.width);
        }
        const int hidden = static_cast<int>(chips.size() - kept);
        widths.push_back(charactersIn(moreWords(hidden)) * CHIP_CHARACTER + 4);
        const std::vector<draw::Box> boxes =
            flowed(widths, feet.statuses, width);
        if (boxes.back().y + CHIP_HEIGHT <= lowest || kept == 0)
        {
            for (std::size_t chip = 0; chip < kept; ++chip)
            {
                feet.chips.push_back({chips[chip].status, boxes[chip]});
            }
            feet.more = boxes.back();
            feet.hidden = hidden;
            feet.firstHidden = chips[kept].status;
            return;
        }
    }
}

// From Part 5's review: the lines of a next move's parts, wrapped to this
// width in Tiny text, whose every character is CHIP_CHARACTER wide, as the
// chips' are, so they're laid out without a canvas: each piece on the line
// before it where it fits, or else starting a line, and a piece too long
// for a line broken at its spaces
std::vector<PartLine> partLines(const std::vector<std::string>& pieces,
                                int width)
{
    const int most = std::max(1, width / CHIP_CHARACTER);
    std::vector<PartLine> lines;
    int used = 0;
    for (std::size_t piece = 0; piece < pieces.size(); ++piece)
    {
        const std::string& text = pieces[piece];
        if (!lines.empty() && used + 1 + charactersIn(text) <= most)
        {
            lines.back().push_back({piece, " " + text});
            used += 1 + charactersIn(text);
            continue;
        }
        std::string line;
        for (std::size_t start = 0; start <= text.size();)
        {
            std::size_t end = text.find(' ', start);
            end = end == std::string::npos ? text.size() : end;
            const std::string word = text.substr(start, end - start);
            if (!line.empty() &&
                charactersIn(line) + 1 + charactersIn(word) > most)
            {
                lines.push_back({{piece, line}});
                line.clear();
            }
            line += (line.empty() ? "" : " ") + word;
            start = end + 1;
        }
        lines.push_back({{piece, line}});
        used = charactersIn(line);
    }
    return lines;
}

// From Part 5's review: keeps only so many of the lines, and only the
// pieces wholly on them, without the comma of one that a dropped piece
// followed, so a plate never shows a piece cut short
void keepLines(std::vector<PartLine>& lines, int room)
{
    const auto kept = static_cast<std::size_t>(std::max(0, room));
    if (lines.size() <= kept)
    {
        return;
    }
    const std::size_t cut = lines[kept].front().piece;
    lines.resize(kept);
    while (!lines.empty() && lines.back().back().piece == cut)
    {
        lines.back().pop_back();
        if (lines.back().empty())
        {
            lines.pop_back();
        }
    }
    if (!lines.empty() && lines.back().back().text.ends_with(','))
    {
        lines.back().back().text.pop_back();
    }
}

// From the look survey's Job 2: how wide the widest of these lines is, in
// Tiny text
int widestLine(const std::vector<PartLine>& lines)
{
    int widest = 0;
    for (const PartLine& line : lines)
    {
        int characters = 0;
        for (const PartPiece& piece : line)
        {
            characters += charactersIn(piece.text);
        }
        widest = std::max(widest, characters * CHIP_CHARACTER);
    }
    return widest;
}

// From the look survey's Job 2: lays out an enemy's next move's plate over
// its name, its foot this far down and its middle this far across, its
// text no wider than this, for this next move. From Job 3, the plate is the
// whole bubble TableBubble.cpp draws: its body, as deep as what it says,
// and its tail, down from that foot to just over the name, in the room the
// name leaves over it; and its words have room for an icon beside them, as
// wide as the place, but for the bubble's sides, allows
void layOutPlate(EnemyParts& parts, int foot, int middle, int room,
                 const NextMove& next)
{
    // From Job 3: the icon beside the words and the gap after it, as the
    // bubble draws them, how far over the name the tail's tip stops, and
    // how wide the text can be, the place's width but for the bubble's sides
    constexpr int ICON_ROOM = 22 + 6;
    constexpr int TIP_GAP = 2;
    const int most = room + PLATE_MARGIN - 2 * PLATE_SIDE;
    parts.lines = partLines(next.pieces, most);
    parts.hits = next.hits > 1;
    const int hitRows = parts.hits ? 1 : 0;
    keepLines(parts.lines, (foot - ENEMY_REGION.y - PLATE_ROWS.parts -
                            PLATE_FOOT) / PART_ROW -
                               hitRows);
    parts.width = std::min(
        std::max(ICON_ROOM + WORDS_WIDTH, widestLine(parts.lines)), most);
    parts.left = middle - parts.width / 2;
    const int depth =
        plateDepth(static_cast<int>(parts.lines.size()) + hitRows);
    parts.plate = {parts.left - PLATE_SIDE, foot - depth,
                   parts.width + 2 * PLATE_SIDE,
                   depth + TAIL_ROOM - TIP_GAP};
    parts.nextTop = parts.plate.y;
    parts.caption = {parts.left, parts.nextTop + PLATE_ROWS.caption,
                     parts.width, PLATE_ROWS.captionHeight};
    parts.intention = {parts.left, parts.nextTop + PLATE_ROWS.intention,
                       parts.width, PLATE_ROWS.intentionHeight};
    parts.partsTop = parts.nextTop + PLATE_ROWS.parts;
}

// The smallest box that holds both of these
draw::Box around(const draw::Box& one, const draw::Box& other)
{
    const int left = std::min(one.x, other.x);
    const int top = std::min(one.y, other.y);
    const int right = std::max(one.x + one.width, other.x + other.width);
    const int foot = std::max(one.y + one.height, other.y + other.height);
    return {left, top, right - left, foot - top};
}

// Every box and point of an enemy's parts, moved by this much
void moveParts(EnemyParts& parts, draw::Point by)
{
    for (draw::Box* box :
         {&parts.box, &parts.square, &parts.figure, &parts.name, &parts.tab,
          &parts.panel, &parts.health, &parts.guard, &parts.more,
          &parts.caption, &parts.intention, &parts.plate})
    {
        *box = moved(*box, by.x, by.y);
    }
    for (Chip& chip : parts.chips)
    {
        chip.box = moved(chip.box, by.x, by.y);
    }
    parts.statuses = {parts.statuses.x + by.x, parts.statuses.y + by.y};
    parts.nextTop += by.y;
    parts.partsTop += by.y;
    parts.left += by.x;
}

}

std::vector<draw::Box> enemyBoxes(std::size_t count)
{
    std::vector<draw::Box> boxes;
    if (count == 0)
    {
        return boxes;
    }
    const int n = static_cast<int>(count);
    const int width = std::min(
        ENEMY_WIDTH, (ENEMY_REGION.width - (n - 1) * ENEMY_GAP) / n);
    const int total = n * width + (n - 1) * ENEMY_GAP;
    int x = ENEMY_REGION.x + (ENEMY_REGION.width - total) / 2;
    for (int box = 0; box < n; ++box)
    {
        boxes.push_back({x, ENEMY_REGION.y, width, ENEMY_REGION.height});
        x += width + ENEMY_GAP;
    }
    return boxes;
}

EnemyParts enemyParts(const std::vector<std::string>& row, std::size_t at,
                      const EnemyLook& look)
{
    EnemyParts parts;
    if (at >= row.size())
    {
        return parts;
    }
    const std::vector<draw::Box> places = enemyBoxes(row.size());
    std::vector<int> middles;
    for (const draw::Box& place : places)
    {
        middles.push_back(place.x + place.width / 2);
    }
    const std::vector<Stance> stood = stances(row, middles);
    const draw::Box& place = places[at];
    const Stance& stance = stood[at];
    parts.back = stance.back;
    parts.square = stance.square;
    const int feet = stance.square.y + stance.square.height;
    parts.figure = {stance.square.x, stance.head, stance.square.width,
                    feet - stance.head};
    parts.box = around(place, stance.square);

    // The names of a row are level, over its tallest creature, with room
    // for "Arrived" under them, and the next move's plate over the name
    int head = stance.head;
    for (const Stance& other : stood)
    {
        head = other.back == stance.back ? std::min(head, other.head) : head;
    }
    parts.tab = {place.x, head - HEAD_GAP - TAB_HEIGHT, place.width,
                 TAB_HEIGHT};
    parts.name = {place.x, parts.tab.y - TAB_GAP - NAME_HEIGHT, place.width,
                  NAME_HEIGHT};
    const int middle = place.x + place.width / 2;
    layOutPlate(parts, parts.name.y - TAIL_ROOM, middle,
                place.width - PLATE_MARGIN, look.next);

    // and what's true of it now under its feet, on the floor it stands on
    const int floor = stance.back ? FLOOR - BACK_RISE : FLOOR;
    const int wide = std::min(place.width - FEET_MARGIN, FEET_WIDTH);
    const UnderFeet under = underFeet(
        {middle - wide / 2, floor + BAR_DOWN, wide, BAR_HEIGHT},
        charactersIn("Guard " + std::to_string(look.guard)), look.statuses);
    parts.panel = under.panel;
    parts.health = under.health;
    parts.guard = under.guard;
    parts.statuses = under.statuses;
    parts.chips = under.chips;
    parts.more = under.more;
    parts.hidden = under.hidden;
    parts.firstHidden = under.firstHidden;
    moveParts(parts, look.offset);
    return parts;
}

UnderFeet underFeet(const draw::Box& bar, int guardCharacters,
                    const rules::StatusPoints& statuses)
{
    UnderFeet feet;
    feet.health = bar;
    const int row = bar.y - BAR_DOWN + ROW_DOWN;
    const int guard = GUARD_ICON + guardCharacters * SMALL_CHARACTER;
    feet.guard = {bar.x, row, guard, ROW_HEIGHT};
    feet.statuses = {bar.x + guard + GUARD_GAP, row};
    const int width = bar.x + bar.width - feet.statuses.x;
    fitChips(feet, statusChips(statuses, feet.statuses, width), width,
             row + ROW_HEIGHT);
    feet.panel = {bar.x - 4, bar.y - 2, bar.width + 8,
                  ROW_DOWN + ROW_HEIGHT - BAR_DOWN + 4};
    return feet;
}

UnderFeet heroFeet(const rules::StatusPoints& statuses)
{
    return underFeet(HERO_HEALTH, HERO_GUARD_CHARACTERS, statuses);
}

std::string chipWords(rules::Status status, int points)
{
    return statusWord(status) + " " + std::to_string(points);
}

int chipWidth(rules::Status status, int points)
{
    const int characters =
        static_cast<int>(chipWords(status, points).size());
    return CHIP_SWATCH + 6 + characters * CHIP_CHARACTER + 4;
}

std::string moreWords(int hidden)
{
    return "+" + std::to_string(hidden);
}

std::vector<Chip> statusChips(const rules::StatusPoints& points,
                              draw::Point at, int width)
{
    std::vector<rules::Status> held;
    std::vector<int> widths;
    for (const rules::Status status : rules::STATUSES)
    {
        if (points[status] > 0)
        {
            held.push_back(status);
            widths.push_back(chipWidth(status, points[status]));
        }
    }
    const std::vector<draw::Box> boxes = flowed(widths, at, width);
    std::vector<Chip> chips;
    for (std::size_t chip = 0; chip < held.size(); ++chip)
    {
        chips.push_back({held[chip], boxes[chip]});
    }
    return chips;
}

bool movedFar(draw::Point from, draw::Point to)
{
    return std::abs(to.x - from.x) > DRAG_DISTANCE ||
           std::abs(to.y - from.y) > DRAG_DISTANCE;
}

draw::Box centeredAt(draw::Point middle, int width, int height)
{
    return {middle.x - width / 2, middle.y - height / 2, width, height};
}

draw::Point middleOf(const draw::Box& box)
{
    return {box.x + box.width / 2, box.y + box.height / 2};
}

draw::Box between(const draw::Box& from, const draw::Box& to,
                  int thousandths)
{
    return {stepTo(from.x, to.x, thousandths),
            stepTo(from.y, to.y, thousandths),
            stepTo(from.width, to.width, thousandths),
            stepTo(from.height, to.height, thousandths)};
}

draw::Box moved(const draw::Box& box, int dx, int dy)
{
    return {box.x + dx, box.y + dy, box.width, box.height};
}

EndBox endBox(int wide, int tall)
{
    // The heading's letters, and the room its line has above them; the box
    // as wide as the wider of the heading and the button, its middle the
    // button's, and its foot under the button
    const int letters = draw::fontSize(END_HEADING) * 3 / 4;
    const int above = (tall - letters) / 2;
    const int width = std::max(wide, END_BUTTON.width) + 2 * END_MARGIN;
    const int top = END_BUTTON.y - END_MARGIN - letters - END_MARGIN;
    const int foot = END_BUTTON.y + END_BUTTON.height + END_MARGIN;
    const int left = END_BUTTON.x + END_BUTTON.width / 2 - width / 2;
    return {{left, top, width, foot - top},
            {left, top + END_MARGIN - above, width, tall}};
}

}
