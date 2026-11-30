// The cave's life on the card table, which moves while nothing else does:
// from the look survey's Job 5, dust in the lamplight, drips, grit, embers
// from the cap lamp, and grit and crumbs at blows and deaths.
#pragma once
#include <cstddef>   // std::size_t, for how many specks there may be
#include <cstdint>   // std::uint32_t and std::uint64_t, for its own dice
#include <vector>    // std::vector, for the specks and when they come
#include "Blows.h"
#include "TableDraw.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// From the look survey's Job 5: the kinds of speck the cave's life is made
// of, each drawn in one call, as TableAmbienceDraw.cpp draws it
enum class SpeckKind
{
    Mote,      // dust drifting in the lamplight, a glow
    Drop,      // water falling from the roof, a short streak
    Splash,    // a drop's spray where it lands on the floor, a glow
    Trickle,   // dust trickling down from the roof, a glow
    Pebble,    // a pebble falling with some of it, a square
    Ember,     // rising from the cap lamp, flickering, a glow that adds
    Grit,      // thrown at a blow, or falling from the dead, a square
    Dust,      // a puff, where grit or a pebble lands or a blow kicks, a
               // glow
    Crumb,     // what a creature that dies crumbles into, a glow
};

// A speck as it is at a time: its kind, where its middle is, how big it is,
// a glow's radius, a square's side or a streak's length, and how much of it
// shows, in thousandths, the alpha its color is drawn with
struct SpeckNow
{
    SpeckKind kind = SpeckKind::Mote;
    draw::Point at;
    int size = 0;
    int strength = 0;

    bool operator==(const SpeckNow&) const = default;
};

// From the look survey's Job 5: draws the sparks a blow of this kind
// strikes where it lands, this many thousandths of the way through IMPACT,
// over everything, as its mark is: a pick's, a hammer's or a blade's steel,
// or a charge, each spark flung on away from whoever struck it, and
// falling, fading as the mark does. Jaws, claws, a wing, a lash, a cry and
// a stone strike none, and from the look survey's seams, only the caver's
// tools strike any, as the path's byCaver says, as in the first build, so
// an enemy's blow throws grit and dust but no sparks. A blow strikes the
// same sparks each time it lands where it does, each spark's way out its
// own, from where that is, so they need no dice, and none is the rules'.
// Each is a short streak and a glow at its head, two calls, the glow from
// the look survey's seams adding its light
void drawSparks(draw::Canvas& canvas, BlowKind kind, const BlowPath& path,
                int after);

// From the look survey's Job 5: the cave's life on the card table, as the
// first build's was. Dust drifts in the lamplight, about three specks for
// each point of Light, so none in the Dark; a drop falls from the roof
// every 0.9 to 2.2 seconds, and splashes on the floor; grit trickles down
// from the roof every 2.5 to 6 seconds, a pebble with some of it; and
// embers rise from the caver's cap lamp, as many as the Light says, and
// none once the caver has fallen, from the look survey's seams each adding
// its light, so it glows against the lit wall. As a blow lands, grit is
// thrown off the side it strikes, back toward whoever struck it, out from
// under the card played at an enemy, and falls to the floor, with a puff of
// dust, kicked up at the caver's feet too when the blow is at the caver;
// and one that dies crumbles into crumbs over its shape as it falls, with
// grit at its feet. The sparks the caver's steel strikes are drawn with its
// mark, over everything, by drawSparks() above, which BlowShapes.cpp calls.
// The first build's three dark scratches at every blow, a mark nothing
// explained, are left out.
//
// The table keeps one, moves it on each time it takes the fight in, and
// draws it over the caver and the enemies' figures, under the lamplight, so
// the lamp lights it as it does them. Its time is the scene's, which a
// test's clock gives, so it may come again, jump or go back: the same time
// again changes nothing, a jump makes nothing that would already be over,
// and going back starts it again from then. Where each speck is follows
// from when it was made and its own numbers, so however often it's moved
// on, it lives the same, frame by frame. It rolls dice of its own, never
// the rules', so nothing in a fight or a run changes, and a test can fix
// its seed: each speck's numbers come from the seed, what made it and
// when. It never holds more than MOST_SPECKS, and draws each speck in one
// call
class Ambience
{
public:
    // The seed of the dice the table's cave's life rolls
    static constexpr std::uint32_t SEED = 0x2545F491u;

    // The most specks there are at once, so a frame never draws more
    static constexpr std::size_t MOST_SPECKS = 150;

    // Starts a cave's life whose dice have this seed, with nothing in it
    // until it's first moved on
    explicit Ambience(std::uint32_t seed = SEED);

    // Moves the cave's life on to the scene's time, from the fight as it's
    // shown then: what's over goes, and what comes by then is made, the
    // blows that have landed since it last moved on, and the deaths. The
    // table calls it each time it takes the fight in, as its update() does,
    // which a frame's draw() and its tip both call, so it can come more
    // than once at the same time
    void update(const Scene& scene);

    // Draws the specks there are at the scene's time, each in one call, as
    // TableAmbienceDraw.cpp says, over the figures and under the lamplight,
    // as the table's draw() calls it
    void draw(draw::Canvas& canvas, const Scene& scene) const;

    // The specks there are at this time, as draw() draws them, which is
    // only what was made by the last update() and not yet over
    std::vector<SpeckNow> specksAt(Ms now) const;

private:
    // What made a speck, each with a stream of its own of the dice
    enum class Stream : std::uint64_t
    {
        Mote,
        Drip,
        Trickle,
        Ember,
        Blow,
        Death,
    };

    // The dice for one speck, or one burst: a run of numbers from the seed,
    // what made it, and a key of its own, from when it was made, so the
    // same thing made at the same time rolls the same, however often the
    // cave's life is moved on
    class Dice
    {
    public:
        // The dice of what this stream made with this key, by this seed
        Dice(std::uint32_t seed, Stream stream, std::uint64_t key);

        // The next number, from low to high
        float roll(float low, float high);

        // The next time, from least to most
        Ms within(Ms least, Ms most);

    private:
        std::uint64_t state_ = 0;
    };

    // A speck as it was made: its kind, when it was made and how long it
    // lasts, where it started and how fast it went, in units a second, how
    // much of gravity pulls it and how much the air slows it, a share of
    // its speed each second, how big it starts and how fast it swells, the
    // floor it lands on, if it does, and where it is in its own wander
    struct Speck
    {
        SpeckKind kind = SpeckKind::Mote;
        Ms born = 0;
        Ms life = 0;
        float x = 0.0f;
        float y = 0.0f;
        float vx = 0.0f;
        float vy = 0.0f;
        float pull = 0.0f;
        float drag = 0.0f;
        float size = 1.0f;
        float swell = 0.0f;
        float floor = -1.0f;
        float phase = 0.0f;
    };

    // Starts again from this time, as at the first update(), or when the
    // clock goes back: the dust already drifting, and the rest to come
    void start(const Scene& scene);

    // Makes the drops that come by this time, and their splashes
    void comeDrips(Ms now);

    // Makes the trickles of grit that come by this time, and their pebbles
    void comeTrickles(Ms now);

    // Keeps as many motes drifting as the scene's Light says
    void comeMotes(const Scene& scene);

    // Makes the embers that rise from the cap lamp by the scene's time
    void comeEmbers(const Scene& scene);

    // Throws what the beats that have landed since the last update() throw:
    // grit at a blow, and crumbs at a death
    void comeBursts(const Scene& scene);

    // Throws grit back from where a blow lands, as its beat comes
    void throwGrit(const Scene& scene, const Beat& beat);

    // Crumbles the creature that dies, as its beat comes
    void crumble(const Scene& scene, const Beat& beat);

    // Keeps a speck, if there's room for it
    void keep(const Speck& speck);

    // A speck of a kind, made at this time at this point, lasting this
    // long, with its wander rolled
    static Speck made(SpeckKind kind, Ms born, Ms life, float x, float y,
                      Dice& dice);

    // Where a speck is at this time, how big, and how much of it shows
    static SpeckNow at(const Speck& speck, Ms now);

    std::uint32_t seed_ = SEED;
    bool started_ = false;
    bool fresh_ = false;              // whether it has only just started
    Ms last_ = 0;                     // the time it last moved on to
    std::vector<Speck> specks_;
    Ms nextDrip_ = 0;
    Ms nextTrickle_ = 0;
    bool embers_ = false;             // whether embers are rising
    Ms nextEmber_ = 0;
    std::vector<Ms> nextMote_;        // for each place a mote may be in
    int lit_ = 0;                     // how many of them the Light keeps
};

}
