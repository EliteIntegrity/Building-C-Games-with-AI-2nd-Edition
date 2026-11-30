// The chamber's rock as the systems meet it: whether a body stands inside
// it, and how a body inside is pushed back out, as rules/systems.h sets
// them out. The rock is the chamber's stalagmites and its wall. Like the
// systems, this is the rules' own.
#pragma once

#include <span>

#include "base/vec2.h"
#include "rules/world.h"

// A chamber's rock, read so that many bodies can be measured against it
// quickly. A chamber laid out by layChamber keeps its stalagmites from left
// to right, so the stalagmites near a body are found without looking at
// the rest. A chamber built by hand may keep them in any order, and then
// they're all looked at. The rock reads the chamber the first time it's
// asked anything, so a rock that's never asked costs nothing, and the
// chamber must stay as it was, and outlast it.
class Rock {
public:
    // Makes the rock of a chamber, to be read when it's first asked.
    explicit Rock(const Chamber& chamber) : chamber_(&chamber) {}

    // Says whether a body of a size at a point stands inside the rock: a
    // stalagmite it overlaps, or the wall.
    bool holds(Vec2 pos, float size) const;

    // Returns where a body of a size at a point is pushed out of the rock
    // to: straight out from the middle of a stalagmite it's inside, or
    // straight back toward the chamber's middle from the wall, to the
    // rock's edge and no farther. A body clear of the rock stays where it
    // is.
    Vec2 pushOut(Vec2 pos, float size) const;

    // Returns stalagmites among which lie all those whose middles are
    // within a distance across of a point: just those, from left to right,
    // if the chamber keeps them in that order, or else all of them.
    std::span<const Stalagmite> across(float x, float within) const;

    // Returns the size of the largest stalagmite, or 0 if there are none.
    float largest() const;

private:
    // Reads the chamber's stalagmites, if they haven't been read yet: their
    // largest size, and whether they're kept from left to right.
    void read() const;

    // Returns where a body of a size at a point is pushed back inside the
    // wall to, or the same point if it's clear of the wall.
    Vec2 insideWall(Vec2 pos, float size) const;

    const Chamber* chamber_ = nullptr;
    // What reading the chamber found, kept once it's been read.
    mutable bool read_ = false;
    mutable bool inOrder_ = false;  // whether they're kept left to right
    mutable float largest_ = 0.0f;  // the largest stalagmite's size
};

// Says whether one stalagmite comes before another from left to right, by
// where its middle is across, then down, then by its size, so that no two
// different stalagmites stand level.
bool comesBefore(const Stalagmite& a, const Stalagmite& b);
