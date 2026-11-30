#pragma once
#include <array>     // std::array, for one count of each status

namespace rules
{

// The five statuses. The hero and every enemy can have any of them
enum class Status
{
    Might,     // each hit deals 1 more, for each point, all fight
    Footing,   // each Guard gained is 1 more, for each point, all fight
    Bleed,     // at the end of its holder's turn, loses that much health,
               // ignoring Guard, then the points halve, rounding down
    Shaken,    // each hit deals 2 less; the points are turns, and drop by
               // 1 at the end of its holder's turn
    Exposed,   // each hit taken deals 2 more; the points are turns, as
               // with Shaken
};

constexpr int STATUS_COUNT = 5;

// How many points of each status someone has, indexed by the status
using StatusPoints = std::array<int, STATUS_COUNT>;

// The points of one status
inline int pointsOf(const StatusPoints& points, Status status)
{
    return points[static_cast<int>(status)];
}

}
