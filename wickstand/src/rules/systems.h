// The systems that advance a run, each one kind of thing, and the play step
// that runs them in a fixed order. Each takes the world, the numbers, the
// play stream and the event list, or as few of them as it needs, so a test
// can build a small world by hand and run one system alone. These are the
// rules' own: the other parts see only the front, and the tests may use
// these too.
//
// A system tells a run's end from the world alone: the caver has fallen
// when its health is 0, and the run is won once the clock has reached the
// run's length. The run goes on while neither is so.
//
// Measures the systems share:
// - The creatures are the crawlers and the Drip Bats together. They share
//   one run of ids, from nextId, and mostCreatures counts them all.
// - A creature's size is its kind's, from the tuning: paleSize, elderSize
//   or batSize. So are what a hit knocks it back by and what its spark is
//   worth.
// - A creature touches the caver when the gap between their bodies is 0 or
//   less, and the gap is the distance between their middles less both
//   sizes.
// - A creature is in the light when its middle is within the lamp's reach
//   of the caver's middle, and in the heart of the light when it's within
//   heartShare of that reach.
// - A time in seconds becomes steps by rounding to the nearest step, so
//   0.8 seconds is 96 steps and 1.05 seconds is 126.
// - The chamber's rock is its stalagmites and its wall. A body is inside a
//   stalagmite when the gap between them is less than 0, the gap being the
//   distance between their middles less both sizes. It's inside the wall
//   when its middle is farther from the chamber's middle than wallReach
//   along the way out to it, less its own size. So the wall is measured
//   along the way out from the chamber's middle, not across to its nearest
//   point. No system leaves the caver or a crawler inside rock.
// - A body pushed out of rock goes to the rock's edge and no farther:
//   straight out from a stalagmite's middle, or straight back toward the
//   chamber's middle from the wall. So a body walking into rock at a slant
//   slides along it.
// - A bat flies over the stalagmites, the crawlers and the caver, so none
//   of them stops it or pushes it, and it pushes none of them. Only the
//   wall stops a bat: no system leaves one inside the wall, and one that
//   would be is pushed straight back toward the chamber's middle, to the
//   wall's edge.
// - A bat's circle is the stretch of distances from the caver's middle
//   from circleNearest to circleFarthest past the light's edge, but never
//   farther than circleMost: its near edge is the lesser of reach +
//   circleNearest and circleMost, and its far edge the lesser of reach +
//   circleFarthest and circleMost. So where the light reaches past
//   circleMost less circleNearest, both edges are circleMost from the
//   caver, and the bats circle inside the light.
// - A bat is taking its turn while it's in its tell or its swoop, and only
//   one bat at a time ever is.
#pragma once

#include <cstdint>
#include <vector>

#include "base/rng.h"
#include "rules/events.h"
#include "rules/run.h"
#include "rules/tuning.h"
#include "rules/world.h"

// What the upgrades taken so far make of the caver, its pick and its lamp.
struct Stats {
    float swingSeconds = 0.0f;   // the time between swings
    float damage = 0.0f;         // what each swing takes off a creature
    float reach = 0.0f;          // how far the pick reaches
    float arc = 0.0f;            // how wide a swing sweeps, in radians
    float walkSpeed = 0.0f;      // how fast the caver walks at full steer
    float gatherRange = 0.0f;    // how near a spark must be to fly to it
    float lampBonus = 0.0f;      // how much farther the light reaches
    float burn = 0.0f;           // health a second lost in the heart
    float heal = 0.0f;           // health a second the caver heals
    bool backswing = false;      // whether a backswing follows each swing
};

// Works out the stats from the upgrades taken, as the design's table says.
// The arc never goes past a full circle.
Stats statsFor(const World& world, const Tuning& tuning);

// Returns how many sparks it takes to go from a level to the next: 5, 8,
// 12, 16, 21, 26, 32 and so on.
int32_t sparksToNextLevel(int32_t level, const Tuning& tuning);

// Returns the world as a run starts it, on the title: the clock at 0, the
// caver standing in the middle with all its health, facing along x and not
// safe, the pick ready, the lamp turned down to lampTitleReach, level 1
// with no sparks gathered toward the sparksToNextLevel(1) it needs, no
// upgrades, no creatures, no sparks, nothing in the tally, and 1 as the
// next id. No pair of Drip Bats has come yet, and the first is due at
// firstPairSeconds. Its chamber is plain: a wall chamberRadius from the
// middle all the way round, and no stalagmites or lost cavers. A run then
// lays out its own by layChamber, and a test can build one by hand.
World startingWorld(const Tuning& tuning);

// Lays out a chamber afresh from the layout stream, as the design gives it,
// drawing everything in this order:
// - The wall: a circle of chamberRadius that wanders in and out by
//   wallWaves waves. The first goes round the chamber twice, and each later
//   one once more than the one before. Each starts at an angle of its own,
//   and rises and falls by a height drawn from wallWaveLowest to
//   wallWaveHighest, divided by 1 + wallWaveFade for each wave before it.
//   Its reach along each way it's held at is the circle's plus every
//   wave's there.
// - The stalagmites: stalagmiteCount of them, each at a spot drawn evenly
//   over the circle of chamberRadius. bigStalagmiteShare of them are from
//   bigStalagmiteSmallest to stalagmiteLargest in size, and the rest from
//   stalagmiteSmallest to smallStalagmiteLargest. One that would stand
//   within middleClear of the middle, within wallGap of the wall or within
//   stalagmiteGap of another, all measured from its edge, is drawn again.
// - The two lost cavers, their oil untaken, each at a spot from
//   lostNearest to lostFarthest from the middle, any way round. One whose
//   middle would lie within lostRoom of a stalagmite's edge or the wall, or
//   within lostApart of the other lost caver's, is drawn again.
// The stalagmites may be drawn layoutTries times in all, and each lost
// caver layoutTries times, and one that never fits is left out, which
// never happens with the design's numbers. The gaps let the caver walk
// between any two stalagmites, and between any of them and the wall, so it
// can always walk from the middle up to both lost cavers.
Chamber layChamber(const Tuning& tuning, Rng& layout);

// Returns how far the lamp's light reaches for the world as it stands,
// phaseSteps into a stage of the run, without changing the world:
// - Title: lampTitleReach.
// - Lighting: from lampTitleReach to the steady reach as play begins,
//   eased by easeOutBack in base/easing.h, so it overshoots a little before
//   it settles.
// - Playing: the steady reach, plus the flare, less the dip, as
//   (steady + flareReach * flare / flare steps) * (1 - dipShare * dip /
//   dip steps), where the flare steps and dip steps are flareSeconds and
//   dipSeconds in steps.
// - Falling: from the steady reach down to 0 over lampOutSeconds, never
//   rising; Over: 0.
// - Won: from the steady reach up to winSwellReach more over
//   winSwellSeconds, never falling, and then staying there.
// The steady reach falls evenly from lampStartReach at 0:00 to lampEndReach
// at the run's length, and adds brightLampReach for each Bright Lamp and
// oilLight for each lost caver whose oil the caver has taken.
float lampReach(const World& world, const Tuning& tuning, Phase phase,
                int32_t phaseSteps);

// Walks the caver as it's steered: its walking closes on the steered
// speed at walkEase, so it speeds up and slows down quickly but not at
// once. Steering of length 100 or more walks at full speed, and less walks
// at that share of it. It faces the way it's steered, and keeps facing
// that way when the steering stops. Its shove moves it too, and dies away
// at caverKnockFade. Wherever its walking or its shove would take it into
// rock, it's pushed back out to the edge, so that it stops at a stalagmite
// or the wall it walks straight into, and slides along one it walks into
// at a slant. Its safe steps count down by one.
void walkCaver(World& world, const Tuning& tuning, Steer steer);

// Brings crawlers out of the dark. Each step, the design's rate for the
// minutes on the clock adds its share of a second to crawlersDue, and a
// crawler comes out each time that passes 1, so they come at an even pace.
// One that comes due while mostCreatures are out, crawlers and bats
// together, is dropped, not saved for later. Each comes out at rest,
// crawlerNearest to crawlerFarthest past the light's edge, measured from
// the caver's middle: from any side alike, except that a caver on the move
// meets headOnShare of them within headOnDegrees of the way it's walking. A
// spot that would put it inside rock is drawn again, up to spotTries draws
// in all, and if every draw would, it doesn't come out, just as one due
// while the most are out doesn't. Its numbers are set from the minutes on
// the clock, it's an elder by a share rising evenly from 0 at elderSeconds
// to elderShare at elderFullSeconds, and it takes the next id. Crawlers
// left more than returnBeyond past the light's edge come back to where a
// new one would come out, at most returnsPerStep a step, keeping their ids
// and numbers. One that finds no spot clear of rock stays where it is. The
// rings come out by bringRing, and not here.
void bringCrawlers(World& world, const Tuning& tuning, Rng& play);

// Brings a ring of crawlers out of the dark all round the caver, in the
// step in which the clock reaches one of ringSeconds, unless the count
// beside it in ringCrawlers is 0. Ring is reported first, at the caver's
// middle, with which ring it is, by its place in ringSeconds from 1, even
// when no room is left for any of its crawlers. Then its crawlers come out,
// Pale Crawlers all, as many as mostCreatures leaves room for, crawlers and
// bats together, and the rest never come:
// - Each comes out at rest, ringNearest to ringFarthest past the light's
//   edge, measured from the caver's middle, the ring's crawlers spaced
//   evenly round the caver from an angle drawn for the ring, and each
//   nudged round by up to ringNudgeDegrees either way.
// - One whose spot would put it inside rock is drawn again, anywhere round
//   the caver, ringNearest to ringFarthest past the light's edge, up to
//   spotTries draws in all, and if every draw would, it doesn't come out.
//   So a ring that meets the wall or a stalagmite comes out on the open
//   floor round the caver, as many of it as fit there.
// - Each has its numbers set from the minutes on the clock, as a Pale
//   Crawler's are in bringCrawlers, and takes the next id in turn.
// - They all wait alike, for one wait drawn for the ring, from
//   ringWaitShortest to ringWaitLongest, so they rush in together.
void bringRing(World& world, const Tuning& tuning, Rng& play,
               std::vector<Event>& events);

// Returns how many Drip Bats may be out at once at the time on the clock:
// the number in mostBats beside the last of batLimitSeconds that the clock
// has reached, so 2 at first, then 4 from 3:00, 6 from 6:00 and 8 from
// 8:00, or 0 before the first of them.
int32_t mostBatsAt(const World& world, const Tuning& tuning);

// Brings a pair of Drip Bats out of the dark, once the clock has reached
// pairDue, if the pair leaves no more bats out than mostBatsAt allows and
// no more creatures than mostCreatures. If it doesn't, the pair waits, and
// comes in the first step that has room for it. The pair:
// - comes out at one spot, batNearest to batFarthest past the light's
//   edge, measured from the caver's middle, drawn as a crawler's is: from
//   any side alike, except that a caver on the move meets headOnShare of
//   them within headOnDegrees of the way it's walking. Over a stalagmite is
//   open air to a bat, but a spot that would put a bat inside the wall is
//   drawn again, up to spotTries draws in all, and if every draw would, the
//   pair doesn't come out in this step;
// - is two bats, arriving and at rest, each the other's mate, with the next
//   two ids in turn. The first circles the way drawn for it, and the second
//   the other way round, and each starts from a point in its weave drawn
//   for it;
// - has its numbers set from the minutes on the clock, m, the same for
//   both: health batHealth + batHealthGrowth m, speed batSpeed +
//   batSpeedGrowth m, swoop speed batSwoopSpeed + batSwoopSpeedGrowth m and
//   damage batDamage + batDamageGrowth m;
// - is counted in pairs, and reported as BatPair, with the first bat's id,
//   where they came out and which pair of the run it is. The next pair is
//   due pairGapSeconds after this one came.
// Then bats left more than returnBeyond past the light's edge come back,
// as crawlers do, to a spot where a new pair would come out, at most
// returnsPerStep a step, arriving again at rest, with their ids, mates and
// numbers. One that finds no spot inside the wall stays where it is.
void bringBats(World& world, const Tuning& tuning, Rng& play,
               std::vector<Event>& events);

// Moves the crawlers. While the run goes on, each walks straight for the
// caver, turning aside around any stalagmite in its way, hurrying through
// the dark and creeping in the light, except one still waiting in its ring.
// That one, with a wait above 0, wants to go nowhere, and its wait counts
// down a step, so it walks from the step after its wait reaches 0, and a
// ring's crawlers rush in together. Once the caver has fallen, they close
// in and wait at its edge. Once the run is won, they flee at fleeShare of
// their speed, turning aside around stalagmites in the same way, and each
// is gone from the world once it's goneBeyond past the light's edge. A
// wait holds a crawler only while the run goes on. A crawler's walking
// closes on the way it wants to go at crawlerEase, and its shove moves it
// too and dies away at knockFade, waiting or not. A stalagmite is in its
// way as turnAhead and turnSide say, and one whose middle lies dead ahead
// may be passed on either side. Then they crowd: two that overlap are
// pushed apart, to crowdShare of their two sizes between their middles,
// and the bigger gives way less. Last of all, every crawler inside rock is
// pushed back out to its edge.
void moveCrawlers(World& world, const Tuning& tuning);

// Moves the Drip Bats, each by what it's doing, and lets them take turns.
// A bat's shove moves it too, and dies away at knockFade. While the run
// goes on:
// - Arriving: it flies straight in toward the caver at its speed, or
//   straight out from it if it's nearer than its circle, until it reaches
//   its circle: no farther than the circle's far edge, flying in, or no
//   nearer than its near edge, flying out. It's circling from then on, and
//   the wait for its turn is drawn, from circlingShortest to
//   circlingLongest.
// - Circling: it flies round the caver at its speed, the way it circles,
//   at a distance from the caver that weaves in and out, from its circle's
//   near edge to its far edge and back once every weaveSeconds. When that
//   distance moves faster than the bat can fly, as when the light flares,
//   the bat closes on it at its speed. However the caver walks, a circling
//   bat is never farther than circleMost from the caver's middle: walked
//   away from faster than it flies, it's carried along. Its wait counts
//   down a step.
// - Tell: it hangs still where its turn found it, and its tell counts down
//   a step. In the step that leaves none, its swoop begins, and BatSwoop is
//   reported: a straight line from where it hangs, through the caver's
//   middle as it stands then, and on swoopPast beyond it, ending sooner
//   only where the bat would first be inside the wall. It flies from the
//   next step on.
// - Swoop: it flies straight on toward its swoopEnd at its swoop speed,
//   whatever the caver does, and once it's there, it's spent, for
//   spentSeconds.
// - Spent: it flutters on at spentSpeed the way it was going, which is the
//   way it swooped, or the way the pick knocked it if a hit cut its turn
//   short, and its flutter counts down a step. In the step that leaves
//   none, it's arriving, to climb back to the edge of the light.
// Then, if no bat is taking its turn, the next turn goes to a circling bat
// whose wait is over or whose mate has died since its last turn: first one
// whose mate has died, then the one whose wait ran out longest ago, then
// the one with the lowest id. It hangs still at once, for tellSeconds, and
// BatTell is reported, and a bat that went first because its mate died
// goes first no longer. So with the design's 0.6 seconds, BatSwoop comes
// 72 steps after BatTell, and a turn can pass to the next bat in the step
// in which the last one's swoop ends.
// Each bat's move is the one it had as the step began: a bat that becomes
// circling, say, first circles in the next step.
// Once the caver has fallen, the bats circle overhead, round the edge of
// the light as it goes out: one arriving flies on to its circle as in
// play, one in its tell, swoop or flutter is circling from then on, and
// none takes a turn. Once the run is won, every bat flees at fleeShare of
// its speed, straight away from the caver, and each is gone from the world
// once it's goneBeyond past the light's edge. Neither reports anything.
void moveBats(World& world, const Tuning& tuning, Rng& play,
              std::vector<Event>& events);

// Lets the creatures that touch the caver hurt it, crawlers and bats alike,
// the lowest id first: a crawler that touches it bites, and a bat that
// touches it hits it, but only while it's swooping. A bat does no harm at
// any other time. A hurt takes the creature's damage off the caver's
// health, never below 0, shoves it away from the creature at caverKnock,
// makes it safe for safeSeconds, starts the lamp's dip, and is reported as
// CaverHurt. While the caver is safe or fallen, nothing hurts it, so a
// swoop that touches it then flies on and does no harm. Every crawler that
// overlaps the caver is then pushed back out to its edge, and one that this
// pushes into rock is pushed back out of the rock, so that it's left
// overlapping the caver rather than inside rock. No bat is pushed.
void biteCaver(World& world, const Tuning& tuning,
               std::vector<Event>& events);

// Swings the pick, and the backswing when one is due. When the pick is
// ready and a creature is within reach, crawler or bat, it swings at the
// nearest one, and is ready again swingSeconds later; when nothing is
// within reach, it waits, ready. Reach is measured from the caver's middle
// to the nearest edge of a body, and so is nearness, with ties going to the
// lowest id. A swing hits every creature within reach any part of whose
// body is inside its arc, and every creature within touchingGap of
// touching the caver, whichever way it is, whatever a bat is doing. Each
// hit takes the swing's damage off, sets the creature's shove to its
// kind's knock-back, away from the caver, and kills it at 0 health. A bat
// in its tell or its swoop that a hit doesn't kill is spent at once, its
// turn over. A killed creature leaves the world at once, drops a spark of
// its worth where it fell, flung at flingSlowest to flingFastest, and is
// counted in the tally. A bat that falls over a stalagmite drops its spark
// at the stalagmite's edge, straight out from its middle, so that the spark
// lies on the floor. When a bat dies, its mate, if it's still alive once
// the swing is done, has no mate from then on, shrieks, and takes the next
// turn, as moveBats gives it. A step's events go Swing, then for each
// creature hit, crawlers and bats together by id, CreatureHurt and then
// CreatureKilled if it died, then BatShriek for each mate that shrieks, in
// the order of the dead bats' ids. With Backswing, each swing is followed
// backswingSeconds later by one aimed the opposite way, whatever is
// behind.
void swingPick(World& world, const Tuning& tuning, Rng& play,
               std::vector<Event>& events);

// Burns the creatures in the heart of the light, crawlers and bats alike,
// with Hot Wick: each loses its share of the burn this step, by id,
// reported as CreatureHurt by HotWick, and dies as one the pick kills does,
// a dead bat's mate shrieking once the burn is done. A burn shoves nothing,
// so it doesn't cut a bat's turn short.
void burnCrawlers(World& world, const Tuning& tuning, Rng& play,
                  std::vector<Event>& events);

// Moves the sparks. A spark lying within the gather range flies to the
// caver from then on, faster and faster, and is gathered when its path
// this step passes within the caver's size of its middle. A gathered spark
// adds its worth to the spark bar and the tally, and is reported as
// SparkGathered. Each time the bar fills, it empties by what the level took
// and keeps the rest, a level begins, a level is owed, the lamp flares, and
// LevelUp is reported. A spark lying on the floor slows to rest at
// flingFade, and goes out sparkSeconds after it fell. Once the run is won,
// every spark flies to the caver and is gathered into the tally, though the
// spark bar and the level stay as they were.
void moveSparks(World& world, const Tuning& tuning,
                std::vector<Event>& events);

// Lets the caver take the oil of every lost caver it has walked up to: one
// whose oil isn't yet taken, with its middle within oilReach of the
// caver's. The oil is then taken, so the light reaches oilLight farther
// from the end of this step on, as lampReach gives it, and OilTaken is
// reported, for each lost caver in the order of the chamber's list. Oil is
// taken only once, and only in play, since this runs only in a step of it.
void takeOil(World& world, const Tuning& tuning, std::vector<Event>& events);

// Heals the caver with Second Wind: a little each step, secondWindHealth
// every secondWindSeconds for each level, never above its most.
void healCaver(World& world, const Tuning& tuning);

// Draws an offer from the play stream. Each card is drawn in turn, from
// the upgrades not yet drawn and not at their most levels, with chances in
// proportion to how often each comes up, and the cards are in the order
// drawn. Field Dressing fills every place the upgrades left can't, and
// while the caver's health is below lowHealthShare of its most, it's always
// the third card.
Offer drawOffer(const World& world, const Tuning& tuning, Rng& play);

// Takes the card at a place in the waiting offer, which raises that
// upgrade a level: Stout Heart also raises the caver's most health and
// heals it, and Field Dressing heals it, never above its most. A level is
// then paid for. If more are owed, the next offer is drawn at once;
// otherwise the offer is gone, and the caver is safe for at least
// afterCardSafeSeconds. With no offer waiting, or a place that isn't 0, 1
// or 2, it changes nothing.
void takeCard(World& world, const Tuning& tuning, Rng& play,
              int32_t place);

// Runs one step of play, in this order:
// 1. The clock advances. If it has reached the run's length, the run is
//    won: Win is reported, and nothing else happens in the step.
// 2. walkCaver, then bringRing, then bringBats, then bringCrawlers, so that
//    when room is short a ring comes out first, then a pair, and then the
//    crawlers at the steady rate. Then moveCrawlers, then moveBats.
// 3. biteCaver, for the crawlers' bites and the bats' swoops alike. If the
//    caver's health is now 0, it falls: Fall is reported, and nothing else
//    happens in the step.
// 4. swingPick, then burnCrawlers, then moveSparks, then takeOil, then
//    healCaver.
// 5. The lamp's reach is set by lampReach, then its flare and dip count
//    down a step, so the reach the creatures meet in a step is the one set
//    at the end of the last.
// 6. If a level is owed and no offer waits, an offer is drawn.
// While an offer waits, it does nothing at all, since the run is held.
void playStep(World& world, const Tuning& tuning, Rng& play, Steer steer,
              std::vector<Event>& events);
