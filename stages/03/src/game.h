#pragma once

#include "art.h"
#include "battle.h"
#include "canvas.h"
#include "run.h"

#include <SDL3/SDL.h>

#include <random>
#include <string>
#include <vector>

// The sound player, from sound.h; the game only keeps a pointer to it.
class Sound;
// The list of sound effects, from sound.h.
enum class Sfx;

// The run on screen: it plays the fights, animates and draws them, offers
// cards after each win, and answers the mouse and keyboard.
class Game {
public:
    // Starts a run; a seed of 0 picks a random one.
    Game(Sound* sound, unsigned seed, const Tuning& tuning = {});

    // Reacts to a mouse or keyboard event already given in game units.
    void handleEvent(const SDL_Event& event);
    // Moves the pointer to a point, as moving the mouse would.
    void pointAt(float x, float y);
    // Clicks at a point, with the right button if right is true.
    void clickAt(float x, float y, bool right = false);
    // Reacts to a key being pressed.
    void pressKey(SDL_Keycode key);
    // Moves every animation on by dt seconds.
    void update(float dt);
    // Draws the whole screen.
    void draw(Canvas& c);
    // Whether the player has asked to quit.
    bool quitRequested() const { return quit_; }

    // The rules and state of the current fight, for scripts that drive the
    // game.
    const Battle& battle() const { return battle_; }
    // The run so far: deck, health and fights won.
    const Run& run() const { return run_; }
    // Whether the game is waiting for the player, with every card in place.
    bool waitingForPlayer() const;
    // Whether the game is waiting for one of the offered cards to be picked.
    bool choosingCard() const;
    // Where the card at this place in the hand rests on screen.
    SDL_FPoint handCardSpot(int handIndex) const;
    // A point on an enemy, for clicking it.
    SDL_FPoint enemySpot(int enemy) const;
    // The middle of the End Turn button.
    SDL_FPoint endTurnSpot() const;
    // The middle of one of the cards offered after a win.
    SDL_FPoint offerSpot(int choice) const;
    // The middle of the button that starts a new run when one ends.
    SDL_FPoint againSpot() const;
    // Whether the run has ended, lost or won, and its last screen is up.
    bool runOver() const;

private:
    // Where a card is heading on screen.
    enum class Spot { Draw, Hand, Played, Discard };

    // A change of spot that a card makes at a set time.
    struct Step {
        float at;
        Spot spot;
    };

    // One card's place and motion on screen.
    struct CardSprite {
        float x = 0.0f;
        float y = 0.0f;
        float angle = 0.0f;
        float scale = 0.4f;
        float targetX = 0.0f;
        float targetY = 0.0f;
        float targetAngle = 0.0f;
        float targetScale = 0.4f;
        float restX = 0.0f;
        float restY = 0.0f;
        float restAngle = 0.0f;
        float playX = 0.0f;
        float playY = 0.0f;
        float wobble = 0.0f;
        Spot spot = Spot::Draw;
        std::vector<Step> steps;
    };

    // A health bar's look: the health it shows and the pale trail behind.
    struct BarLook {
        float shown = 0.0f;
        float trail = 0.0f;
        float holdUntil = 0.0f;
        float guardPop = 0.0f;
        int lastHealth = 0;
        int lastGuard = 0;
    };

    // How one enemy looks on screen: where it lives, where its bar and plan
    // go, and how it flashes, flinches, guards, rages and dies.
    struct Foe {
        SDL_FPoint home;
        SDL_FRect box;
        SDL_FPoint intent;
        float barWidth = 200.0f;
        BarLook bar;
        float flash = 0.0f;
        float flinch = 0.0f;
        float hunker = 0.0f;
        float death = 0.0f;
        float anger = 0.0f;
        float pop = 0.0f;
        float dripWait = 1.0f;
    };

    // Words or numbers that float up from where something happened.
    struct Floater {
        std::string text;
        float x;
        float y;
        float size;
        Color color;
        float age = 0.0f;
        float life = 1.1f;
    };

    // How a particle is drawn.
    enum class Look { Spark, Glint, Dust };

    // A spark, a glint of light or a puff of dust.
    struct Particle {
        float x;
        float y;
        float vx;
        float vy;
        float size;
        float life;
        float gravity;
        Color color;
        Look look;
        float age = 0.0f;
    };

    // A speck of dust drifting through the lamplight.
    struct Mote {
        float x;
        float y;
        float vx;
        float vy;
        float size;
        float phase;
    };

    // A water drop that forms on a stalactite, falls and splashes.
    struct Drip {
        float x = 0.0f;
        float y = 0.0f;
        float vy = 0.0f;
        float grow = 0.0f;
        bool active = false;
        float wait = 2.0f;
        float rippleX = 0.0f;
        float rippleY = 0.0f;
        float rippleAge = 9.0f;
    };

    // The parts of a fight, and what comes after it: a card to choose, or
    // the end of the run, lost or won.
    enum class Stage {
        Player,
        Discarding,
        Enemies,
        Won,
        Choosing,
        Lost,
        Victory
    };

    // What a click would play a card on, besides an enemy's number.
    static constexpr int noTarget = -1;
    // The caver, as a target for cards that don't hurt anyone.
    static constexpr int caverTarget = -2;

    // Adds a step to a card, keeping its steps in time order.
    static void addStep(CardSprite& card, float at, Spot spot);
    // Eases a health bar toward its fighter's health and Guard.
    static void updateBar(BarLook& look, const Fighter& fighter, float time,
                          float dt);

    // Starts a fresh run with a new shuffle.
    void newRun();
    // Starts the run's next fight and resets the screen for it.
    void startFight();
    // Clears the screen's state and shows the start of the current fight.
    void resetScreen();
    // Works out where each enemy of the fight stands on screen.
    void placeFoes();
    // Turns the Battle's card moves into timed steps for the card sprites.
    void takeMoves();
    // Lays the hand out in a fan and works out where each card belongs.
    void layoutHand();
    // Moves the cards toward where they belong.
    void updateCards(float dt);
    // Runs the enemies' turn, the end of a fight and the card choice.
    void updateStage(float dt);
    // Moves on the flashes, the health bars and the lamp.
    void updateLooks(float dt);
    // Moves on the particles, floating words, dust and drips.
    void updateEffects(float dt);
    // Starts the enemies' turn with the first enemy still alive.
    void beginEnemyTurn();
    // Returns the next living enemy after this one, or -1.
    int nextActor(int after) const;
    // Makes the acting enemy's move and shows what it did.
    void resolveEnemy();
    // Starts the caver's next turn, showing the lamp burn down.
    void beginPlayerTurn();
    // Returns the card under a point, or -1.
    int cardAt(float x, float y) const;
    // Returns the living enemy under a point, or -1.
    int enemyAt(float x, float y) const;
    // Works out what a click at this point would play a card on: an enemy's
    // number, caverTarget, or noTarget.
    int targetAt(int card, float x, float y) const;
    // Picks up a card, puts it back, or says it can't be paid for.
    void chooseCard(int card);
    // Plays a card from the hand at a target.
    void playCard(int card, int target);
    // Ends the caver's turn, if it is the caver's turn.
    void endTurn();
    // Takes one of the cards offered after a win into the deck.
    void pickOffer(int choice);
    // Returns the offered card under a point, or -1.
    int offerAt(float x, float y) const;
    // Whether any card in the hand can be paid for.
    bool anyPlayable() const;
    // Where a card sits in the hand, or -1.
    int handIndexOf(int card) const;
    // Counts the cards shown resting in or flying to a spot.
    int countAt(Spot spot) const;
    // Rolls a random number for effects (never for the rules).
    float random(float lo, float hi);
    // Plays a sound effect, if there is sound.
    void sfx(Sfx effect, float volume = 1.0f, float pitch = 1.0f);
    // Adds words that float up from a point.
    void floatText(const std::string& text, float x, float y, float size,
                   Color color);
    // Throws out a burst of particles from a point.
    void burst(float x, float y, int count, Color color, float speed,
               float gravity, Look look);
    // Shows big words across the screen for a moment.
    void showBanner(const std::string& text, const std::string& sub);
    // Shows the lamp burning down at the start of a turn.
    void burnLamp();
    // How bright the lamp looks, from 0 to 8, easing after its Light.
    float lampLevel() const;

    // How the caver stands this frame.
    CaverPose caverPose() const;
    // How a Crawler looks this frame.
    CrawlerPose crawlerPose(int foe) const;
    // How a Drip Bat looks this frame.
    BatPose batPose(int foe) const;
    // How The Unlit looks this frame.
    UnlitPose unlitPose(int foe) const;
    // Where an enemy's body is this frame, for sparks and the lamp's beam.
    SDL_FPoint foePoint(int foe) const;
    // Where the headlamp would like to point this frame.
    SDL_FPoint lampTarget() const;
    // How strongly the lamp shines this frame, flicker and all.
    float lampPower() const;
    // How visible the enemies are in the lamp's light this frame.
    float foeLight() const;
    // The words that tell the player what to do next, if any.
    std::string hint() const;
    // The help for whatever the pointer is over, if any.
    std::string tooltip() const;
    // The help for an enemy's next move, minding what the lamp shows.
    std::string intentHelp(int foe) const;
    // The name of the fight's enemies, such as "THE DRIP BATS".
    std::string foesName() const;
    // What the acting enemy is doing, for the banner.
    std::string enemyTurnWords() const;
    // Draws the cave, the fighters, the light and the effects.
    void drawWorld(Canvas& c) const;
    // Draws one enemy.
    void drawFoe(Canvas& c, int foe) const;
    // Draws a health bar, with Guard and a name, centered on x.
    void drawBar(Canvas& c, float x, float y, float w, const Fighter& fighter,
                 const BarLook& look, const std::string& name,
                 int preview) const;
    // Draws what an enemy will do next, as far as the lamp shows it.
    void drawIntent(Canvas& c, int foe) const;
    // Draws Stamina, Light, the piles, the End Turn button and hints.
    void drawHud(Canvas& c) const;
    // Draws the lamp's gauge: its Light, a pip for each point, and what the
    // dark is hiding.
    void drawLamp(Canvas& c) const;
    // Draws the run's fights as a path down the cave, marking the one the
    // caver is on.
    void drawTrack(Canvas& c) const;
    // Draws one pile of cards with its count.
    void drawPile(Canvas& c, SDL_FPoint at, int count, int topCard,
                  const char* label) const;
    // Draws the cards in the hand and in flight.
    void drawCards(Canvas& c) const;
    // Draws one card where it is now.
    void drawCard(Canvas& c, int card) const;
    // Draws the arrow from the chosen card to the pointer.
    void drawAim(Canvas& c) const;
    // Draws the floating words and the banner.
    void drawWords(Canvas& c) const;
    // Draws the help box for whatever the pointer is over.
    void drawTooltip(Canvas& c) const;
    // Draws the cards offered after a win.
    void drawOffers(Canvas& c) const;
    // Draws the screen that ends a run, lost or won.
    void drawRunEnd(Canvas& c) const;

    Sound* sound_;
    Tuning tuning_;
    unsigned seed_;
    std::mt19937 dice_;
    Run run_;
    Battle battle_;
    Cave cave_;
    std::vector<CardSprite> cards_;
    std::vector<int> handOrder_;
    std::vector<Foe> foes_;
    std::vector<Floater> floaters_;
    std::vector<Particle> particles_;
    std::vector<Mote> motes_;
    std::vector<CardKind> offers_;
    Drip drip_;
    std::string bannerText_;
    std::string bannerSub_;
    float bannerAge_ = 99.0f;
    Stage stage_ = Stage::Player;
    int actor_ = -1;
    Move actorMove_{MoveKind::Bite, 0};
    bool acted_ = false;
    int picked_ = -1;
    float pickedAt_ = 0.0f;
    float time_ = 0.0f;
    float stageTime_ = 0.0f;
    float schedule_ = 0.0f;
    float shuffleSoundAt_ = -1.0f;
    int selected_ = -1;
    int hovered_ = -1;
    int topDiscard_ = -1;
    SDL_FPoint mouse_{640.0f, 360.0f};
    bool quit_ = false;
    BarLook caverBar_;
    float lightShown_ = 0.0f;
    float lampFlare_ = 0.0f;
    float lampDim_ = 1.0f;
    float lampSputter_ = 0.0f;
    float burnAge_ = 9.0f;
    int burnPip_ = -1;
    float beamAngle_ = 0.0f;
    float swingAge_ = 9.0f;
    float caverHurt_ = 0.0f;
    float guardPulse_ = 0.0f;
    float slashAge_ = 9.0f;
    SDL_FPoint slashAt_{0.0f, 0.0f};
    float shake_ = 0.0f;
    float endTurnGlow_ = 0.0f;
};
