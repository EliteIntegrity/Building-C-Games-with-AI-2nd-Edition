// The helpers for our tests of the cave's life on the card table, from the
// look survey's Job 5: a fight as the cave's life sees it, played out beat
// by beat as the table plays it, and the cave's life moved on, a frame at a
// time, with its specks counted and found by kind.
#pragma once
#include <algorithm>   // std::count_if, for specks of a kind
#include <cstddef>     // std::size_t, for places among the events
#include <string>      // std::string, for decks and ids
#include <vector>      // std::vector, for specks, beats and decks
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/Playback.h"
#include "screen/table/TableAmbience.h"
#include "screen/table/TableLayout.h"
#include "../../contracts/TestHelpers.h"

namespace cave
{

namespace table = screen::table;
using table::Ambience;
using table::Ms;
using table::SpeckKind;
using table::SpeckNow;

// A time for the tests to start at
constexpr Ms START = 1000;

// How often a frame comes, as at 60 a second
constexpr Ms FRAME = 16;

// A hand of Pick Swings, which hit one enemy each
inline const std::vector<std::string> SWINGS = {
    "pick_swing", "pick_swing", "pick_swing", "pick_swing", "pick_swing"};

// No beats, for a fight with nothing playing out
inline const std::vector<table::Beat> NO_BEATS;

// A fight on the card table as the cave's life sees it: its View, the fight
// as it's shown, and the playing out of a choice's events, beat by beat, as
// the table plays them
struct Fight
{
    rules::Fight fight;
    rules::FightView view;
    table::Shown shown;
    table::Playback playback;

    // A fight against these enemies, at this Light, with this deck
    Fight(const std::vector<std::string>& enemies, int light,
          const std::vector<std::string>& deck = SWINGS)
        : fight(realData().catalog, lit(setupWith(deck, enemies), light)),
          view(fight.view()), shown(table::shownOf(view, fight.events()))
    {
    }

    // The setup at this Light
    static rules::FightSetup lit(rules::FightSetup setup, int light)
    {
        setup.light = light;
        return setup;
    }

    // Makes a choice, and starts playing out its events at this time
    void choose(const rules::Choice& choice, Ms now)
    {
        const std::size_t first = fight.events().size();
        ::choose(fight, choice);
        view = fight.view();
        playback.start(shown, fight.events(), first, view, now);
    }

    // The scene at this time, the playing out moved on to it
    table::Scene at(Ms now)
    {
        if (playback.playing())
        {
            playback.advance(now);
            if (!playback.playing())
            {
                shown = playback.shown();
            }
        }
        const bool playing = playback.playing();
        table::Scene scene{playing ? playback.shown() : shown, view,
                           realData().catalog,
                           playing ? playback.beats() : NO_BEATS};
        scene.now = now;
        scene.playing = playing;
        return scene;
    }

    // When the first beat from the playing out that's a blow, or of this
    // kind, starts
    Ms beatOf(rules::EventKind kind) const
    {
        for (const table::Beat& beat : playback.beats())
        {
            if (beat.event.kind == kind &&
                (kind != rules::EventKind::Damaged || table::isBlow(
                                                          beat.event)))
            {
                return beat.start;
            }
        }
        FAIL("no such beat");
        return 0;
    }
};

// Moves the cave's life on, a frame at a time, from one time to another,
// and hands each frame's specks, after it, to each()
template <typename Each>
inline void live(Ambience& life, Fight& on, Ms from, Ms to, Ms step, Each each)
{
    for (Ms now = from; now <= to; now += step)
    {
        life.update(on.at(now));
        each(now, life.specksAt(now));
    }
}

// Moves the cave's life on, a frame at a time, from one time to another
inline void live(Ambience& life, Fight& on, Ms from, Ms to, Ms step = FRAME)
{
    live(life, on, from, to, step, [](Ms, const std::vector<SpeckNow>&) {});
}

// How many of the specks are of this kind
inline int countOf(const std::vector<SpeckNow>& specks, SpeckKind kind)
{
    return static_cast<int>(std::count_if(
        specks.begin(), specks.end(),
        [kind](const SpeckNow& speck) { return speck.kind == kind; }));
}

// The specks of this kind
inline std::vector<SpeckNow> ofKind(const std::vector<SpeckNow>& specks,
                                    SpeckKind kind)
{
    std::vector<SpeckNow> found;
    for (const SpeckNow& speck : specks)
    {
        if (speck.kind == kind)
        {
            found.push_back(speck);
        }
    }
    return found;
}

// The average height of these specks on the screen, down from its top
inline int meanY(const std::vector<SpeckNow>& specks)
{
    REQUIRE_FALSE(specks.empty());
    long long sum = 0;
    for (const SpeckNow& speck : specks)
    {
        sum += speck.at.y;
    }
    return static_cast<int>(sum / static_cast<long long>(specks.size()));
}

// Where the caver's cap lamp is, standing still: on its cap, as the
// caver's painting has it
constexpr screen::draw::Point LAMP = {
    table::CAVER_BOX.x + table::CAVER_BOX.width * 58 / 100,
    table::CAVER_BOX.y + table::CAVER_BOX.height * 4 / 100};

}
