// The vocabulary's statuses: the five the hero and every enemy can have,
// and their points.
#pragma once

namespace rules
{

// How much less damage each hit of a Shaken attacker deals, whatever its
// points: the design's fixed number
constexpr int SHAKEN_LESS = 2;

// How much more damage each hit on an Exposed target deals, whatever its
// points: the design's fixed number
constexpr int EXPOSED_MORE = 2;

// The five statuses, which the hero and every enemy can have, each as a
// number of points. ApplyStatus gives points. The only other change is as
// a holder's turn ends, when its Bleed halves and its Shaken and Exposed
// each drop by 1. Fight.h says just when, and what a hit and a Guard come
// to with them
enum class Status
{
    // Each hit its holder makes deals 1 more damage for each point, for the
    // whole fight
    Might,

    // Each time a Guard effect its holder carries out lands, it gives 1
    // more Guard for each point, for the whole fight
    Footing,

    // As its holder's turn ends, its holder loses health equal to its
    // points, ignoring Guard, and then its points halve, rounding down. It
    // isn't a hit, so nothing that changes a hit's damage changes it
    Bleed,

    // Each hit its holder makes deals SHAKEN_LESS less damage. Its points
    // are turns: they drop by 1 as its holder's turn ends
    Shaken,

    // Each hit on its holder deals EXPOSED_MORE more damage. Its points are
    // turns, as Shaken's are
    Exposed,
};

// Every status, in the order a turn's end deals with them, and the order
// the View and describe() give them in
inline constexpr Status STATUSES[] = {Status::Might, Status::Footing,
                                      Status::Bleed, Status::Shaken,
                                      Status::Exposed};

// The points of each status that someone has. All of them 0 is no statuses
struct StatusPoints
{
    int might = 0;
    int footing = 0;
    int bleed = 0;
    int shaken = 0;
    int exposed = 0;

    // The points of this status
    int operator[](Status status) const;

    // The points of this status, to change them
    int& operator[](Status status);

    bool operator==(const StatusPoints&) const = default;
};

}
