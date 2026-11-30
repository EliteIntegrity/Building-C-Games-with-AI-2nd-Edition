// From the look survey's Job 2: the table of how big each creature is drawn
// on the card table, and which ones fly, as CreatureSizes.h says.
#include "CreatureSizes.h"
#include <cstddef>   // std::size_t, for places in the row
#include "TableLayout.h"

namespace screen::table
{

namespace
{

// A creature's size: its id, the side of its square on the front of the
// row, and how much of the square's height its painting fills, from its
// feet, in thousandths, as the painting's own shape is
struct Size
{
    const char* id;
    int side;
    int height;
};

// Every creature in the data, from the largest. The first build's sizes
// are kept for the creatures it had, and the book's game's own are sized
// beside them: the bosses largest, a beetle or a bat small. The heights are
// the paintings' own, from the top of what's painted to the feet
constexpr Size SIZES[] = {
    {"unlit", 200, 969},
    {"last_lamplighter", 196, 984},
    {"deep_warden", 190, 981},
    {"swarm_mother", 180, 971},
    {"moth_queen", 176, 818},
    {"stone_eater", 176, 646},
    {"cave_shade", 176, 389},
    {"pale_crawler", 170, 349},
    {"lamp_thief", 170, 959},
    {"pale_twin", 164, 984},
    {"lost_prospector", 164, 981},
    {"pale_listener", 164, 893},
    {"blind_eel", 160, 974},
    {"tunnel_worm", 160, 984},
    {"pale_leech", 150, 159},
    {"silt_crab", 150, 521},
    {"rock_mimic", 150, 716},
    {"cave_spider", 140, 452},
    {"gas_pocket", 130, 969},
    {"cave_cricket", 124, 914},
    {"wick_moth", 116, 779},
    {"dust_beetle", 110, 412},
    {"drip_bat", 104, 640},
    {"glowworm_swarm", 100, 972},
};

// The size of any other enemy, and the share of its square it fills
constexpr int OTHER_SIDE = 130;
constexpr int OTHER_HEIGHT = 800;

// From the look survey's Job 2: how small a crowded row's creatures can be
// drawn, alike, in thousandths, at the least
constexpr int LEAST_SCALE = 500;

// The size of the creature with this id, or nullptr if it has none of its
// own
const Size* sizeOf(const std::string& id)
{
    for (const Size& size : SIZES)
    {
        if (id == size.id)
        {
            return &size;
        }
    }
    return nullptr;
}

// Whether any two creatures side by side, these sides wide, their middles
// so far across, would come nearer than FIGURE_GAP, as their squares are
// drawn
bool tooNear(const std::vector<int>& sides, const std::vector<int>& middles)
{
    for (std::size_t one = 0; one + 1 < sides.size(); ++one)
    {
        const int right = middles[one] - sides[one] / 2 + sides[one];
        const int left = middles[one + 1] - sides[one + 1] / 2;
        if (left - right < FIGURE_GAP)
        {
            return true;
        }
    }
    return false;
}

}

int creatureSide(const std::string& id)
{
    const Size* size = sizeOf(id);
    return size != nullptr ? size->side : OTHER_SIDE;
}

int creatureHeight(const std::string& id)
{
    const Size* size = sizeOf(id);
    return size != nullptr ? size->height : OTHER_HEIGHT;
}

bool creatureFlies(const std::string& id)
{
    return id == "drip_bat" || id == "wick_moth";
}

bool hasOwnSize(const std::string& id)
{
    return sizeOf(id) != nullptr;
}

std::vector<Stance> stances(const std::vector<std::string>& row,
                            const std::vector<int>& middles)
{
    // Each at its own size, and when the row is crowded, every second one
    // further back and smaller, and then all smaller alike if they must be
    std::vector<int> sides;
    for (const std::string& id : row)
    {
        sides.push_back(creatureSide(id));
    }
    const bool crowded = tooNear(sides, middles);
    for (std::size_t place = 1; crowded && place < sides.size(); place += 2)
    {
        sides[place] = sides[place] * BACK_SCALE / 1000;
    }
    std::vector<int> drawn = sides;
    for (int scale = 1000; scale > LEAST_SCALE && tooNear(drawn, middles);)
    {
        scale -= 10;
        for (std::size_t place = 0; place < sides.size(); ++place)
        {
            drawn[place] = sides[place] * scale / 1000;
        }
    }

    // Each stands on its floor, or flies above it, in the middle of its
    // place
    std::vector<Stance> stood;
    for (std::size_t place = 0; place < row.size(); ++place)
    {
        const bool back = crowded && place % 2 == 1;
        const int scale = back ? BACK_SCALE : 1000;
        const int floor = back ? FLOOR - BACK_RISE : FLOOR;
        const int lift =
            creatureFlies(row[place]) ? FLIGHT * scale / 1000 : 0;
        const int side = drawn[place];
        const int feet = floor - lift;
        stood.push_back(
            {{middles[place] - side / 2, feet - side, side, side},
             feet - side * creatureHeight(row[place]) / 1000, back});
    }
    return stood;
}

}
