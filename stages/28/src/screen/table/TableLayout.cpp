// Where the card table's enemies, cards and statuses go, as
// TableLayout.h says.
#include "TableLayout.h"
#include <algorithm>   // std::min and std::clamp, for boxes and figures
#include <cmath>       // std::cos and std::sin, for a turned card
#include <cstdlib>     // std::abs, for how far a press has moved
#include "screen/PartText.h"

namespace screen::table
{

namespace
{

// The height of a tall box, which reaches the floor, and from playtest 7,
// how far down it its figure's place starts, under the panel and the next
// move's plate, the same whatever the panel holds, so the figure never
// moves; and the height of a short box, and the width of a short box's
// figure
constexpr int TALL_HEIGHT = FLOOR - 60;
constexpr int TALL_FIGURE_TOP = 196;
constexpr int SHORT_HEIGHT = 182;
constexpr int SHORT_FIGURE = 96;

// From playtest 7: the gap between the panel's foot and the next move's
// plate, in a tall box and a short one
constexpr int TALL_PLATE_GAP = 12;
constexpr int SHORT_PLATE_GAP = 6;

// From Part 5's review: where the rows of a next move's plate go, under its
// top, in a tall box or a short one: its caption's, its kind's, and the
// first of its parts' lines, and how far its foot is under its last row
struct PlateRows
{
    int caption = 0;
    int captionHeight = 0;
    int intention = 0;
    int intentionHeight = 0;
    int parts = 0;
};
constexpr PlateRows TALL_PLATE = {3, 18, 21, 30, 52};
constexpr PlateRows SHORT_PLATE = {2, 16, 18, 24, 43};
constexpr int PLATE_FOOT = 4;

// The health at which an enemy's figure fills all the room it has, and the
// share of that room, in percent, that one with no health would have
constexpr int FULL_SIZE_HEALTH = 30;
constexpr int LEAST_SIZE = 70;

// The space between two short boxes side by side, and between a chip and
// the next
constexpr int SHORT_GAP = 16;
constexpr int CHIP_GAP = 4;

// The number this many thousandths of the way from one to another
int stepTo(int from, int to, int thousandths)
{
    return from + (to - from) * thousandths / 1000;
}

// The boxes of one row of this many boxes, each this wide and tall, this
// far apart, at this height, in the middle of the enemies' region
void addRow(std::vector<draw::Box>& boxes, std::size_t count, int width,
            int height, int gap, int y)
{
    const int n = static_cast<int>(count);
    const int total = n * width + (n - 1) * gap;
    int x = ENEMY_REGION.x + (ENEMY_REGION.width - total) / 2;
    for (int box = 0; box < n; ++box)
    {
        boxes.push_back({x, y, width, height});
        x += width + gap;
    }
}

// From Part 5's review: how deep a next move's plate is, from its top, with
// this many lines under its kind, in a tall box or a short one
int plateDepth(bool compact, int rows)
{
    const PlateRows& plate = compact ? SHORT_PLATE : TALL_PLATE;
    return rows > 0 ? plate.parts + rows * PART_ROW + PLATE_FOOT
                    : plate.intention + plate.intentionHeight + PLATE_FOOT;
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

// From Part 5's review: the chips of a short panel there's room for, their
// feet no lower than this: all of them, or as many as leave room for the
// chip saying how many more there are, after them
void fitChips(EnemyParts& parts, const std::vector<Chip>& chips, int lowest)
{
    if (chips.empty() || chips.back().box.y + CHIP_HEIGHT <= lowest)
    {
        parts.chips = chips;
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
            flowed(widths, parts.statuses, parts.width);
        if (boxes.back().y + CHIP_HEIGHT <= lowest || kept == 0)
        {
            for (std::size_t chip = 0; chip < kept; ++chip)
            {
                parts.chips.push_back({chips[chip].status, boxes[chip]});
            }
            parts.more = boxes.back();
            parts.hidden = hidden;
            parts.firstHidden = chips[kept].status;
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
// followed, so a short box never shows a piece cut short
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

}

bool compactRows(std::size_t count)
{
    return count > ROOMY_ENEMIES;
}

std::vector<draw::Box> enemyBoxes(std::size_t count)
{
    std::vector<draw::Box> boxes;
    if (count == 0)
    {
        return boxes;
    }
    if (!compactRows(count))
    {
        addRow(boxes, count, ENEMY_WIDTH, TALL_HEIGHT, ENEMY_GAP,
               ENEMY_REGION.y);
        return boxes;
    }

    // Two rows, the first with the extra one, each box as wide as its row
    // leaves room for, up to the usual width
    const std::size_t first = (count + 1) / 2;
    const int perRow = static_cast<int>(first);
    const int width = std::min(
        ENEMY_WIDTH,
        (ENEMY_REGION.width - (perRow - 1) * SHORT_GAP) / perRow);
    const int top = ENEMY_REGION.y + 2;
    addRow(boxes, first, width, SHORT_HEIGHT, SHORT_GAP, top);
    addRow(boxes, count - first, width, SHORT_HEIGHT, SHORT_GAP,
           top + SHORT_HEIGHT + ROW_GAP);
    return boxes;
}

EnemyParts enemyParts(const draw::Box& box, bool compact,
                      const rules::StatusPoints& statuses,
                      const NextMove& next)
{
    EnemyParts parts;
    parts.box = box;
    parts.compact = compact;
    int y = box.y;
    if (!compact)
    {
        parts.figure = {box.x, box.y + TALL_FIGURE_TOP, box.width,
                        box.height - TALL_FIGURE_TOP};
        parts.left = box.x + 10;
        parts.width = box.width - 20;
        parts.name = {parts.left, y + 4, parts.width, 28};
        parts.health = {parts.left, y + 34, parts.width, 22};
        parts.guard = {parts.left, y + 60, parts.width, 24};
        parts.statuses = {parts.left, y + 88};
    }
    else
    {
        const int figure = std::min(SHORT_FIGURE, box.width / 3);
        parts.figure = {box.x, box.y, figure, box.height};
        parts.left = box.x + figure + 12;
        parts.width = box.width - figure - 20;
        parts.name = {parts.left, y + 2, parts.width, 26};
        parts.health = {parts.left, y + 30, parts.width, 18};
        parts.guard = {parts.left, y + 50, parts.width, 22};
        parts.statuses = {parts.left, y + 74};
    }

    // The panel reaches down past its statuses' chips, and the next move's
    // plate starts a gap under it. From Part 5's review, in a short box the
    // chips take only what the plate's caption, kind and hits leave
    const int gap = compact ? SHORT_PLATE_GAP : TALL_PLATE_GAP;
    const int bottom = box.y + box.height;
    parts.hits = next.hits > 1;
    const int hitRows = parts.hits ? 1 : 0;
    const std::vector<Chip> chips =
        statusChips(statuses, parts.statuses, parts.width);
    if (compact)
    {
        fitChips(parts, chips, bottom - plateDepth(true, hitRows) - gap - 4);
    }
    else
    {
        parts.chips = chips;
    }
    int foot = parts.statuses.y + 2;
    for (const Chip& chip : parts.chips)
    {
        foot = chip.box.y + chip.box.height + 4;
    }
    if (parts.hidden > 0)
    {
        foot = parts.more.y + parts.more.height + 4;
    }
    const int panelX = compact ? parts.left - 8 : box.x;
    parts.panel = {panelX, y, box.x + box.width - panelX, foot - y};
    parts.nextTop = foot + gap;
    const PlateRows& rows = compact ? SHORT_PLATE : TALL_PLATE;
    parts.caption = {parts.left, parts.nextTop + rows.caption, parts.width,
                     rows.captionHeight};
    parts.intention = {parts.left, parts.nextTop + rows.intention,
                       parts.width, rows.intentionHeight};
    parts.partsTop = parts.nextTop + rows.parts;

    // and the move's parts the lines that are left, and the plate is as
    // deep as what it says
    parts.lines = partLines(next.pieces, parts.width);
    if (compact)
    {
        keepLines(parts.lines,
                  (bottom - PLATE_FOOT - parts.partsTop) / PART_ROW -
                      hitRows);
    }
    const int said = static_cast<int>(parts.lines.size()) + hitRows;
    parts.plate = {parts.left - PLATE_SIDE, parts.nextTop,
                   parts.width + 2 * PLATE_SIDE, plateDepth(compact, said)};
    return parts;
}

draw::Box figureBox(const draw::Box& area, int mostHealth)
{
    const int room = std::min(area.width, area.height);
    const int health = std::clamp(mostHealth, 0, FULL_SIZE_HEALTH);
    const int share =
        LEAST_SIZE + (100 - LEAST_SIZE) * health / FULL_SIZE_HEALTH;
    const int side = room * share / 100;
    return {area.x + (area.width - side) / 2,
            area.y + area.height - side, side, side};
}

namespace
{

// From Chapter 28: how far the middle of the card at this place in a hand of
// this many is from the hand's middle, across: CARD_STEP apart, or closer
// so the ends are no more than FAN_WIDTH apart
int offMiddle(std::size_t place, std::size_t count)
{
    const int n = static_cast<int>(count);
    const int at = static_cast<int>(place);
    const int step = n > 1 ? std::min(CARD_STEP, FAN_WIDTH / (n - 1)) : 0;
    return (2 * at - (n - 1)) * step / 2;
}

}

draw::Box cardBox(std::size_t place, std::size_t count, bool lifted)
{
    // On the arc, a card off the middle by off is lower by off squared
    // over its width, near enough for an arc so much wider than the hand
    const int off = offMiddle(place, count);
    const int x = HAND_MIDDLE + off - CARD_WIDTH / 2;
    if (lifted)
    {
        return {std::clamp(x, RISE_MARGIN,
                           draw::SCREEN_WIDTH - RISE_MARGIN - CARD_WIDTH),
                HAND_TOP - LIFT, CARD_WIDTH, CARD_HEIGHT};
    }
    return {x, HAND_TOP + off * off / (2 * FAN_RADIUS), CARD_WIDTH,
            CARD_HEIGHT};
}

int cardTurn(std::size_t place, std::size_t count)
{
    // As the arc turns where the card's middle is: by its distance along
    // the arc over the arc's radius, in thousandths of a radian
    return offMiddle(place, count) * 1000 / FAN_RADIUS;
}

bool onCard(draw::Point point, const draw::Box& box, int turn)
{
    // The point, turned back about the box's middle, as the card was
    // turned, is in the box if it's no further across or down from the
    // middle than the box's sides, its far edges the next box's, as a
    // Box's are
    const double radians = static_cast<double>(turn) / 1000.0;
    const double dx = point.x + 0.5 - (box.x + box.width / 2);
    const double dy = point.y + 0.5 - (box.y + box.height / 2);
    const double across = dx * std::cos(radians) + dy * std::sin(radians);
    const double down = -dx * std::sin(radians) + dy * std::cos(radians);
    return across >= -box.width / 2.0 && across < box.width / 2.0 &&
           down >= -box.height / 2.0 && down < box.height / 2.0;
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

}
