// The look: draws each frame from the flow and the run, without changing
// either. It and the app are the only parts that use SDL.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "base/rng.h"
#include "base/vec2.h"
#include "flow/flow.h"
#include "look/paint.h"
#include "look/signs.h"

struct SDL_Renderer;
struct SDL_Texture;

// Where a list of the upgrades taken stands, in look/fit.h.
namespace fit {
struct TakenList;
}

// Draws each frame into the window: the lit cave in the 640 by 360 view,
// with the HUD, the cards and the screens over it, and then the view
// scaled up to fill as much of the window as it can. The cave is dark
// everywhere, and light is added where the lamp and the glows reach.
class Look {
public:
    // Makes what drawing needs, with the window's renderer: the view, the
    // light, and the art's pictures as textures.
    explicit Look(SDL_Renderer* renderer);

    // Frees what drawing made.
    ~Look();

    // Can't be copied, since it owns its textures.
    Look(const Look&) = delete;
    // Can't be copied, since it owns its textures.
    Look& operator=(const Look&) = delete;

    // Says whether everything drawing needs was made.
    bool ready() const;

    // Draws a whole frame of the flow into the window, ready to be shown.
    void draw(const Flow& flow);

private:
    // A swing of the pick, kept while its sweep is drawn.
    struct Sweep {
        float angle = 0.0f;  // the way it was aimed
        float arc = 0.0f;    // how wide it swept, in radians
        float reach = 0.0f;  // how far it reached from the caver's middle
        float way = 1.0f;    // which way round it swept: 1 or -1
        float age = 0.0f;    // how long since it began, in seconds
    };

    // A banner across the middle of the view, or a note at its foot, kept
    // while it's shown.
    struct Banner {
        std::string words;   // what it says
        float shown = 0.0f;  // how long it's been shown, in seconds
    };

    // What the look remembers about a creature, by its id: the body that
    // trails behind a crawler, how far it has walked or flown, for its legs
    // and wings, and how long it still flashes white or burns.
    struct Body {
        int32_t id = 0;
        Vec2 links[3];          // a crawler's body behind its head
        float stride = 0.0f;    // how far it has gone, in pixels
        float flash = 0.0f;     // seconds left of its white flash
        float burning = 0.0f;   // seconds left of its Hot Wick glow
    };

    // The kinds of bit that fly about: ichor, dust and embers.
    enum class Bit : uint8_t { Ichor, Dust, Ember };

    // A bit flying about, which falls or fades.
    struct Particle {
        Bit kind = Bit::Dust;
        Vec2 pos;
        Vec2 vel;
        float height = 0.0f;  // how far above the floor it is
        float rise = 0.0f;    // how fast it's rising
        float age = 0.0f;
        float life = 1.0f;
        float size = 1.0f;
        uint32_t color = 0;
    };

    // The kinds of mark left on the floor.
    enum class MarkKind : uint8_t { Foot, Stain };

    // A mark on the floor, which fades.
    struct Mark {
        MarkKind kind = MarkKind::Foot;
        Vec2 pos;
        float age = 0.0f;
        float life = 1.0f;
        float size = 1.0f;
        uint32_t color = 0;
        uint32_t seed = 0;
    };

    // A flash of light, as where the pick strikes, which fades quickly.
    struct Flash {
        Vec2 pos;
        float radius = 0.0f;
        float age = 0.0f;
        float life = 0.1f;
        uint32_t color = 0;
    };

    // The kinds of thing that dress the floor.
    enum class Dress : uint8_t { Pebbles, Crack, Rubble, Puddle, Fungus,
                                 Bones };

    // One thing lying on the floor, from the chamber's seed.
    struct Dressing {
        Dress kind = Dress::Pebbles;
        Vec2 pos;
        float angle = 0.0f;
        uint32_t seed = 0;
    };

    // Starts afresh for a new run: lays its floor's dressing out from its
    // seed, and lets go of every effect of the last one.
    void startRun(const Flow& flow);

    // Starts the effects of what happened over the last frame.
    void react(const Flow& flow);

    // Moves the effects and what's remembered of each creature on by a
    // number of seconds.
    void advance(const World& world, float dt);

    // Moves what's remembered of each creature on, and forgets the dead.
    void followBodies(const World& world, float dt);

    // Returns what's remembered of a creature, or nullptr.
    const Body* bodyOf(const std::vector<Body>& bodies, int32_t id) const;

    // Adds a drop of ichor flying from a point, or a puff of dust.
    void addIchor(Vec2 at, Vec2 way, uint32_t color, float speed);
    void addDust(Vec2 at, float size);

    // Returns where the light's middle is: the lamp on the caver's helmet,
    // or where the helmet rolled after a fall.
    Vec2 lampAt(const Flow& flow) const;

    // Returns how far the light reaches as it's drawn, flickering a little
    // and more as the oil runs low.
    float drawnReach(const Flow& flow) const;

    // Returns where a point in the chamber is in the view.
    Vec2 toScreen(Vec2 at) const { return at - cam_; }

    // Says whether a point in the chamber is in the view, give or take.
    bool onView(Vec2 at, float margin) const;

    // The world, in world.cpp: the floor's tiles, the rock beyond the
    // wall, the floor's dressing, the lost cavers' remains, the marks, the
    // shadows beneath things, the stalagmites, the caver and its pick.
    void drawFloor();
    void drawWall(const World& world);
    void drawDressing(const World& world);
    void drawRemains(const World& world);
    void drawMarks();
    void drawShadows(const Flow& flow);
    void drawStalagmites(const World& world);
    void drawCaver(const Flow& flow);
    void drawPick(Vec2 body, float facing);

    // The creatures, in creatures.cpp: the crawlers, from the top of the
    // view down, the bats above their shadows, and the bits flying about.
    void drawCrawlers(const Flow& flow);
    void drawBats(const Flow& flow);
    void drawParticles();

    // The light, in light.cpp: the light map, multiplied over the world,
    // with the stalagmites' shadows; then what glows, added on top: the
    // flame, the sparks, the fungus, the eyes in the dark, the embers, the
    // pick's faint arc and its sweep; and the dust in the lamplight.
    void drawLight(const Flow& flow);
    void drawStalagmiteShadows(const World& world, Vec2 lamp, float reach);
    void drawGlowing(const Flow& flow);
    void drawEyes(const Flow& flow, float reach);
    void drawArc(const Flow& flow);
    void drawSweeps(Vec2 caver);
    void drawMotes(const World& world);

    // What's drawn over the run, in screens.cpp: the red at the edges, the
    // HUD, the banner, the title, the cards, each with its number now and
    // once taken, and the run's end, with how far the view has drifted up
    // beneath it.
    void drawEdges(const Flow& flow);
    void drawHud(const Flow& flow);
    void drawBanner();
    void drawTitle(const Flow& flow);
    void drawCards(const Flow& flow);
    void drawCard(const Flow& flow, int32_t place);
    void drawChange(const Flow& flow, Upgrade upgrade, float middle,
                    float top, float alpha);
    void drawEnd(const Flow& flow);
    float endDrift() const;

    // The pause screen over the dimmed run, the upgrades taken so far,
    // which it and the cards both show, and the note at the foot of the
    // view, in pause.cpp.
    void drawPause(const Flow& flow);
    void drawTaken(const Flow& flow, const fit::TakenList& list,
                   float alpha = 1.0f);
    void drawNote();

    // Draws the dev screen over the dimmed run, in dev.cpp.
    void drawDev(const Flow& flow);

    paint::Brush brush_;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* view_ = nullptr;   // the view, drawn at its own size
    SDL_Texture* light_ = nullptr;  // the light, at half the view's size
    Vec2 cam_;                      // the chamber's point at the view's corner
    uint64_t seed_ = 0;             // the seed of the run being drawn
    bool started_ = false;          // whether a run has been drawn yet
    uint64_t lastDrawn_ = 0;        // when the last frame was drawn, in ns
    float time_ = 0.0f;             // real seconds since the look began
    float shake_ = 0.0f;            // how far the view shakes, in pixels
    float hurt_ = 0.0f;             // how red the edges flush, from 0 to 1
    float shownHealth_ = 0.0f;      // the health the bar's pale trail shows
    float cardsUp_ = 0.0f;          // seconds the cards have been up
    float endUp_ = 0.0f;            // seconds the results have been up
    float wordsUp_ = 0.0f;          // seconds their words have faded in
    float sweepWay_ = 1.0f;         // which way round the next sweep goes
    float frameSeconds_ = 0.0f;     // this frame's seconds, 0 while held
    signs::ArcAim arcAim_;          // the way the pick's arc is drawn aimed
    float stepIn_ = 0.0f;           // pixels until the caver's next step
    float foot_ = 1.0f;             // which foot steps next: 1 or -1
    Rng effects_;                   // the look's own random numbers
    std::vector<Sweep> sweeps_;
    std::vector<Body> crawlerBodies_;  // in the order of their ids
    std::vector<Body> batBodies_;      // in the order of their ids
    std::vector<Particle> particles_;
    std::vector<Mark> marks_;
    std::vector<Flash> flashes_;
    std::vector<Dressing> dressing_;   // in order from left to right
    std::vector<size_t> order_;        // crawlers from the top down
    std::optional<Banner> banner_;
    std::optional<Banner> note_;       // the note at the foot, if any
};
