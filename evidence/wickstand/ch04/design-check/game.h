// The rules of Wickstand: the caver, the creatures, the lamp and the run.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "mathx.h"
#include "upgrades.h"

// The size of the view in game pixels; the window shows it scaled up.
inline constexpr int kViewW = 640;
inline constexpr int kViewH = 360;

// How long a run lasts, in seconds, if the caver doesn't fall first.
inline constexpr float kRunLength = 600.0f;

// The caver's size, in game pixels from the middle to the edge.
inline constexpr float kCaverRadius = 6.0f;

// How long sparks glow on the floor before they go out, in seconds.
inline constexpr float kSparkLife = 45.0f;

// The stages the game moves through, from the title to the results.
enum class Phase : uint8_t {
    Title,     // the title, with the lamp barely lit
    Lighting,  // the lamp flaring up as a run begins
    Playing,   // the run itself
    Choosing,  // the run held while the player picks an upgrade
    Paused,    // the run held until the player comes back
    Falling,   // the caver down and the lamp going out
    Ending,    // ten minutes up, and the creatures fleeing
    Results    // the tally of the run
};

// The two kinds of creature that come out of the dark.
enum class Kind : uint8_t { Crawler, Bat };

// The moves a Drip Bat goes round as it attacks: it closes in, hangs in
// the air for a moment, dives, then wheels away to come round again.
enum class BatMove : uint8_t { Approach, Hover, Swoop, Wheel };

// Every sound the game can ask for.
enum class Sound : uint8_t {
    Swing, Hit, CrawlerDie, BatDie, Spark, LevelUp, Select, Choose, Hurt,
    Heal, Drip, Rumble, Strike, Fall, Win, Heartbeat, Squeak, Sizzle, Pause
};

// A request for a sound, with where it comes from and how loud it is.
struct Cue {
    Sound sound = Sound::Swing;
    float pan = 0.0f;     // -1 for the far left, up to 1 for the far right
    float volume = 1.0f;  // 1 for the sound's full volume
    float pitch = 1.0f;   // 1 for the sound's own pitch
};

// The presses the game responds to, from the keyboard or a gamepad.
enum class Key : uint8_t {
    Confirm, Back, Pause, Left, Right, One, Two, Three, Restart, Other
};

// A creature from the dark: a Pale Crawler or a Drip Bat.
struct Creature {
    Kind kind = Kind::Crawler;
    bool big = false;        // an elder crawler, grown huge
    bool dead = false;       // killed, and about to be cleared away
    BatMove move = BatMove::Approach;
    Vec2 pos;                // where it is on the floor
    Vec2 vel;                // how fast it's going, in pixels a second
    Vec2 knock;              // the shove from the last hit, dying away
    Vec2 body[3];            // a crawler's body segments, behind its head
    Vec2 swoop;              // the direction of a bat's swoop
    float radius = 5.0f;
    float health = 1.0f;
    float maxHealth = 1.0f;
    float speed = 30.0f;
    float damage = 5.0f;
    float flash = 0.0f;      // seconds left of its white flash when hit
    float burning = 0.0f;    // seconds left of its scorch glow
    float stride = 0.0f;     // how far its legs or wings have moved
    float timer = 0.0f;      // seconds left in a bat's current move
    float turn = 1.0f;       // which way a bat wheels, 1 or -1
    float dripIn = 2.0f;     // seconds until a bat lets a drop fall
    float blink = 0.0f;      // a clock for blinking, so eyes don't sync
    float wait = 0.0f;       // seconds a crawler watches from the dark
};

// A spark dropped by a dead creature, glowing until it's gathered.
struct Spark {
    Vec2 pos;
    Vec2 vel;
    float age = 0.0f;
    float pull = 0.0f;    // seconds it has been flying to the caver
    int value = 1;
    bool homing = false;  // flying to the caver
};

// A glowcap mushroom, which heals the caver who picks it.
struct Glowcap {
    Vec2 pos;
    float age = 0.0f;
};

// The kinds of short-lived bits that fly about.
enum class Bit : uint8_t { Ichor, Dust, Ember, Drop, Twinkle };

// One short-lived bit: a drop of ichor, a puff of dust or an ember.
struct Particle {
    Bit kind = Bit::Dust;
    Vec2 pos;
    Vec2 vel;
    float height = 0.0f;  // how far above the floor it is
    float rise = 0.0f;    // how fast it's rising, or falling if below 0
    float age = 0.0f;
    float life = 1.0f;
    float size = 1.0f;
    uint32_t color = 0;   // written as 0xRRGGBB
};

// The kinds of marks left on the floor.
enum class MarkKind : uint8_t { Foot, Stain, Ripple };

// A mark on the floor that fades: a footprint, a stain or a ripple.
struct Mark {
    MarkKind kind = MarkKind::Foot;
    Vec2 pos;
    float angle = 0.0f;
    float age = 0.0f;
    float life = 1.0f;
    float size = 1.0f;
    uint32_t color = 0;   // written as 0xRRGGBB
};

// A brief light, such as the flash of a pick striking home.
struct Flash {
    Vec2 pos;
    float age = 0.0f;
    float life = 0.2f;
    float radius = 20.0f;
    uint32_t color = 0xffffff;
};

// One swing of the pick, kept while it's drawn.
struct Swing {
    float age = 99.0f;   // seconds since it began
    float angle = 0.0f;  // the direction it was aimed in
    float arc = 2.0f;    // how wide it swept, in radians
    float reach = 30.0f;
    float sweep = 1.0f;  // 1 to sweep one way, -1 to sweep back
};

// A stalagmite, which blocks the way and throws a shadow.
struct Pillar {
    Vec2 pos;
    float radius = 10.0f;
    uint32_t seed = 0;
};

// The kinds of things that lie about on the floor.
enum class DecalKind : uint8_t {
    Pebbles, Rubble, Crack, Puddle, Fungus, Bones, Remains
};

// Something on the floor of the chamber, drawn but never touched.
struct Decal {
    DecalKind kind = DecalKind::Pebbles;
    Vec2 pos;
    float angle = 0.0f;
    uint32_t seed = 0;
};

// The caver: the one the player steers.
struct Caver {
    Vec2 pos;
    Vec2 vel;
    Vec2 knock;              // the shove from the last hit, dying away
    float facing = 0.0f;     // the way the caver faces, in radians
    float health = 50.0f;
    float shownHealth = 50.0f;  // trails behind health, for the bar
    float hurt = 0.0f;       // seconds left of safety after being hit
    float swingIn = 0.0f;    // seconds until the pick is ready again
    float stride = 0.0f;     // how far the caver has walked
    float stepIn = 0.0f;     // distance to go until the next footprint
    int foot = 1;            // which foot steps next, 1 or -1
};

// The tally of a run, for the results.
struct Tally {
    int crawlers = 0;
    int bats = 0;
    int elders = 0;
    int sparks = 0;
    int level = 1;
    float time = 0.0f;
    bool won = false;
};

// A rectangle in view pixels.
struct Box {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
};

// Returns where one of the offered upgrades' cards sits in the view.
Box cardBox(int index, int count);

// The whole game: the chamber, the caver and everything in the dark.
class Game {
public:
    // Builds a chamber for the title screen, starting from a seed.
    explicit Game(uint64_t seed);

    // Moves the game on by dt seconds, with the caver steered by move.
    void update(float dt, Vec2 move);

    // Responds to a key or button being pressed.
    void press(Key key);

    // Responds to the mouse moving over, or clicking, a point in the view.
    void point(Vec2 at, bool click);

    // Holds the run if one is under way, as when the window loses focus.
    void pauseIfPlaying();

    // Shows a short line of text near the bottom of the view.
    void toast(const char* text);

    // Returns how far the lamp's light reaches right now.
    float lightRadius() const;

    // Returns how far the chamber wall is from the middle, at an angle.
    float wallRadius(float angle) const;

    // Says whether the whole of a circle is inside the chamber walls.
    bool insideChamber(Vec2 p, float margin) const;

    // Says how many sparks the next level needs.
    int sparksNeeded() const { return needed; }

    Phase phase = Phase::Title;
    Phase pausedFrom = Phase::Playing;  // where to go back to after a pause
    float phaseTime = 0.0f;  // seconds since the current phase began
    float clock = 0.0f;      // seconds since the game began, for animation
    float runTime = 0.0f;    // seconds of the run played so far
    bool quit = false;       // set when the player asks to quit

    Caver caver;
    Stats stats;
    UpLevels levels{};
    Vec2 lamp;               // where the lamp's light comes from
    std::vector<Creature> creatures;
    std::vector<Spark> sparks;
    std::vector<Glowcap> glowcaps;
    std::vector<Particle> particles;
    std::vector<Mark> marks;
    std::vector<Flash> flashes;
    std::vector<Pillar> pillars;
    std::vector<Decal> decals;
    std::array<Swing, 2> swings{};  // the main swing and the backswing

    int level = 1;
    int gathered = 0;        // sparks gathered towards the next level
    std::array<Up, 3> offer{};
    int offerCount = 0;
    int selected = 0;        // the card the keyboard or mouse is on
    Tally tally;
    float bestTime = 0.0f;   // the longest run since the game started
    bool newBest = false;    // whether the last run beat the one before

    float shake = 0.0f;      // how hard the view shakes, in pixels
    float hurtGlow = 0.0f;   // the red at the edges after a hit, 0 to 1
    float flare = 0.0f;      // the lamp's flare after a level, 0 to 1
    std::string banner;      // a message across the middle of the view
    float bannerAge = 99.0f;
    std::string note;        // a short note near the bottom of the view
    float noteAge = 99.0f;
    std::vector<Cue> cues;   // sounds asked for, which main plays
    // Measuring only: damage taken by kind, and bat hits by move.
    float hurtByBats = 0.0f;
    float hurtByCrawlers = 0.0f;
    float hurtByElders = 0.0f;
    int batHitsByMove[4] = {};
    int batsMade = 0;

private:
    // Lays out a new chamber: its walls, stalagmites and floor.
    void buildChamber();
    // Sets a few creatures lurking in the dark, for the title screen.
    void addLurkers();
    // Starts a new run from the beginning, in a new chamber.
    void startRun();
    // Moves the caver, and leaves footprints.
    void moveCaver(float dt, Vec2 move);
    // Brings creatures out of the dark as the minutes pass.
    void spawn(float dt);
    // Sends a ring of crawlers in from every side at once.
    void closeIn(int count);
    // Finds a place in the dark, just beyond the light, for a creature.
    Vec2 darkSpot(float minExtra, float maxExtra);
    // Adds a Pale Crawler at a point.
    void addCrawler(Vec2 p, bool big);
    // Adds a Drip Bat at a point.
    void addBat(Vec2 p);
    // Moves every creature, and keeps them from piling up.
    void moveCreatures(float dt);
    // Brings creatures left far behind back out of the dark nearby.
    void recycle();
    // Moves one crawler towards the caver, or away at the end.
    void moveCrawler(Creature& c, float dt, float light);
    // Moves one bat through its approach, hover, dive and wheel.
    void moveBat(Creature& c, float dt);
    // Turns a direction aside when a stalagmite is in the way.
    Vec2 steer(Vec2 pos, Vec2 dir, float radius) const;
    // Pushes crawlers apart so they crowd instead of stacking.
    void separate();
    // Pushes a circle out of the stalagmites and back inside the walls.
    void keepInside(Vec2& pos, float radius) const;
    // Says whether a point is inside, or close to, a stalagmite.
    bool inPillar(Vec2 p, float margin) const;
    // Hurts the caver when creatures touch it.
    void touchCaver();
    // Swings the pick at the nearest creature when it's ready.
    void swingPick(float dt);
    // Swings the pick one way, hitting everything in its arc.
    void strike(float angle, int slot);
    // Returns the nearest creature within reach, or -1 if there's none.
    int nearestCreature(float reach) const;
    // Takes health off a creature and knocks it back.
    void hurt(Creature& c, float damage, Vec2 dir);
    // Kills a creature, dropping its sparks.
    void kill(Creature& c);
    // Burns creatures close to the lamp, once Hot Wick is taken.
    void scorch(float dt);
    // Moves sparks, and gathers those that reach the caver.
    void moveSparks(float dt);
    // Adds gathered sparks to the count, and levels up when it's full.
    void gather(int value);
    // Picks up glowcaps the caver walks over.
    void moveGlowcaps(float dt);
    // Removes dead creatures from the list.
    void clearDead();
    // Ages and moves particles, marks, flashes and messages.
    void tickEffects(float dt);
    // Lets water drip in the dark now and then.
    void drip(float dt);
    // Beats the caver's heart when health runs low.
    void heartbeat(float dt);
    // Notices when the caver finds something on the floor.
    void explore();
    // Holds the run and shows three upgrades to choose from.
    void openChoice();
    // Picks three different upgrades to offer.
    void rollOffer();
    // Takes the upgrade on a card, if the cards are ready.
    void choose(int index);
    // Holds the run.
    void pause();
    // Goes back to the run after a pause.
    void resume();
    // Ends the run with the caver down and the lamp going out.
    void fall();
    // Ends the run with the caver still standing after ten minutes.
    void win();
    // Moves on to the results.
    void showResults();
    // Shows a message across the middle of the view.
    void announce(const char* text);
    // Asks for a sound.
    void cue(Sound sound, float pan = 0.0f, float volume = 1.0f,
             float pitch = 1.0f);
    // Returns how far left or right a point is, for the sound's pan.
    float panFor(Vec2 p) const;
    // Adds a drop of ichor flying from a creature.
    void addIchor(Vec2 p, Vec2 dir, uint32_t color, float speed);
    // Adds a puff of dust.
    void addDust(Vec2 p, float size);
    // Returns how far the light reaches, before flicker and phases.
    float baseLight() const;

    Rng rng;   // for the rules, so a seed always plays the same way
    Rng fx;    // for the look and sound, which don't change the rules
    float wallAmp[5]{};
    float wallPhase[5]{};
    std::vector<int> remains;   // the decals that are someone's remains
    std::vector<bool> remainsSeen;
    std::vector<int> gridHead;  // the first crawler in each grid cell
    std::vector<int> gridNext;  // the next crawler in the same cell
    float savedPhaseTime = 0.0f;
    float spawnDebt = 0.0f;
    int nextWave = 0;
    int needed = 5;
    int pendingLevels = 0;
    int combo = 0;           // sparks gathered in quick succession
    float comboTimer = 0.0f;
    int sparkCues = 0;       // spark sounds asked for this frame
    float sweepSide = 1.0f;
    float backswingIn = -1.0f;
    float backswingAngle = 0.0f;
    float dripIn = 1.0f;
    float beatIn = 0.0f;
    float sizzleIn = 0.0f;
    Vec2 dropSpot;           // where the lamp rolls to when the caver falls
};
