// Where the card table's enemies, cards and statuses go, as
// TableLayout.h says.
#include "TableLayout.h"
#include <algorithm>   // std::min and std::clamp, for boxes and figures
#include <cstdlib>     // std::abs, for how far a press has moved

namespace screen::table
{

namespace
{

// The height of a tall box, which reaches the floor, and of its panel, over
// its figure, and of a short box, and the width of a short box's figure
constexpr int TALL_HEIGHT = FLOOR - 60;
constexpr int TALL_PANEL = 184;
constexpr int SHORT_HEIGHT = 182;
constexpr int SHORT_FIGURE = 96;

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

EnemyParts enemyParts(const draw::Box& box, bool compact)
{
    EnemyParts parts;
    parts.compact = compact;
    if (!compact)
    {
        parts.panel = {box.x, box.y, box.width, TALL_PANEL};
        parts.figure = {box.x, box.y + TALL_PANEL + 4, box.width,
                        box.height - TALL_PANEL - 4};
        parts.left = box.x + 10;
        parts.width = box.width - 20;
        // From playtest 4, the name and health sit a little higher, so the
        // intention's plate, with its Next tab on its top edge, has room
        const int y = parts.panel.y;
        parts.name = {parts.left, y + 4, parts.width, 28};
        parts.health = {parts.left, y + 34, parts.width, 22};
        parts.intention = {parts.left, y + 68, parts.width, 36};
        parts.partsTop = y + 108;
        return parts;
    }
    const int figure = std::min(SHORT_FIGURE, box.width / 3);
    parts.figure = {box.x, box.y, figure, box.height};
    parts.panel = {box.x + figure + 4, box.y, box.width - figure - 4,
                   box.height};
    parts.left = parts.panel.x + 8;
    parts.width = parts.panel.width - 16;
    const int y = box.y;
    parts.name = {parts.left, y + 2, parts.width, 26};
    parts.health = {parts.left, y + 30, parts.width, 18};
    parts.intention = {parts.left, y + 60, parts.width, 30};
    parts.partsTop = y + 94;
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

draw::Box cardBox(std::size_t place, std::size_t count, bool lifted)
{
    const int n = static_cast<int>(count);
    const int at = static_cast<int>(place);
    const int total = n * CARD_WIDTH + (n - 1) * CARD_GAP;
    int x = HAND_AREA.x;
    int step = CARD_WIDTH + CARD_GAP;
    if (total <= HAND_AREA.width)
    {
        x += (HAND_AREA.width - total) / 2;
    }
    else
    {
        step = (HAND_AREA.width - CARD_WIDTH) / (n - 1);
    }
    return {x + at * step, HAND_TOP - (lifted ? LIFT : 0), CARD_WIDTH,
            CARD_HEIGHT};
}

std::vector<Chip> statusChips(const rules::StatusPoints& points,
                              draw::Point at, int width)
{
    std::vector<Chip> chips;
    int x = at.x;
    int y = at.y;
    for (const rules::Status status : rules::STATUSES)
    {
        if (points[status] <= 0)
        {
            continue;
        }
        if (x + CHIP_WIDTH > at.x + width)
        {
            x = at.x;
            y += CHIP_HEIGHT + CHIP_GAP;
        }
        chips.push_back({status, {x, y, CHIP_WIDTH, CHIP_HEIGHT}});
        x += CHIP_WIDTH + CHIP_GAP;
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
