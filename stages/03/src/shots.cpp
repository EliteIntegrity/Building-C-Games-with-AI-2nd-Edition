#include "shots.h"

#include "canvas.h"
#include "game.h"

#include <string>

namespace {

// How long one frame lasts while the script runs.
constexpr float frameTime = 1.0f / 60.0f;

// Drives a Game with pretend clicks and saves what the screen shows.
class ShotScript {
public:
    // Gets ready to drive a run drawn with this renderer.
    ShotScript(SDL_Renderer* renderer, const char* folder);
    // Runs the script and returns how many pictures failed to save.
    int run();

private:
    // Lets the game run for a while at 60 frames a second.
    void wait(float seconds);
    // Waits until the game is ready for the player, or the fight is over.
    void waitForPlayer();
    // Waits until an enemy's hit lands on the caver.
    void waitForHit();
    // Waits until the lamp has been put out.
    void waitForDark();
    // Waits until the cards on offer after a win can be picked.
    void waitForOffer();
    // Waits until a fight of the run has begun and the player can act.
    void waitForFight(int fight);
    // Waits until the run's last screen is up.
    void waitForRunEnd();
    // Draws one frame of the game, timing how long the drawing takes.
    void drawFrame();
    // Draws the current frame and saves it as a PNG file.
    void save(const char* name);
    // Writes how long frames took to draw into timing.txt.
    void saveTiming();
    // Finds a card of a kind that can be played now, or -1.
    int findCard(CardKind kind) const;
    // Picks the next card as a careful player would, or -1 to end the turn:
    // light first, then Guard against the coming hits, then attacks.
    int chooseCard() const;
    // How much the living enemies would hit for if the turn ended now.
    int incoming() const;
    // Returns the living enemy with the least health, or -1.
    int weakest() const;
    // Points at a card, clicks it and then clicks an enemy.
    void playCard(int handIndex, int enemy);
    // Plays cards until none is worth playing, then ends the turn.
    void playTurn();
    // Clicks the End Turn button.
    void endTurn();
    // Plays turns until the fight is won or lost.
    void finishFight();
    // Picks one of the cards on offer after a win.
    void pickOffer(int choice);
    // Whether it is the caver's turn in a fight that isn't over.
    bool fighting() const;

    SDL_Renderer* renderer_;
    std::string folder_;
    Canvas canvas_;
    Game game_;
    int failures_ = 0;
    int frames_ = 0;
    int slowFrames_ = 0;
    Uint64 drawTicks_ = 0;
    Uint64 slowestTicks_ = 0;
};

ShotScript::ShotScript(SDL_Renderer* renderer, const char* folder)
    : renderer_(renderer),
      folder_(folder),
      canvas_(renderer),
      game_(nullptr, 7u)
{
    SDL_CreateDirectory(folder);
}

int ShotScript::run()
{
    // Fight 1: the first hand with the run's track at the top, and a card
    // aimed; then the fight is played out and the cards it wins are shown.
    wait(1.6f);
    save("01-first-hand");
    const int first = chooseCard();
    if (first >= 0) {
        const SDL_FPoint card = game_.handCardSpot(first);
        game_.pointAt(card.x, card.y);
        wait(0.3f);
        game_.clickAt(card.x, card.y);
        const SDL_FPoint enemy = game_.enemySpot(weakest());
        game_.pointAt(enemy.x, enemy.y);
        wait(0.35f);
        save("02-aim");
        game_.clickAt(enemy.x, enemy.y);
        waitForPlayer();
    }
    finishFight();
    waitForOffer();
    save("03-offer");
    pickOffer(0);

    // Fights 2 to 4, taking the first card offered after each.
    for (int fight = 2; fight <= 4; ++fight) {
        waitForFight(fight);
        if (fight == 2) {
            wait(0.5f);
            save("04-fight-2");
        }
        finishFight();
        waitForOffer();
        pickOffer(0);
    }

    // Fight 5, The Unlit: its grasp, its plan to put the lamp out, the
    // lamp going out, a turn in the dark, and the run won.
    waitForFight(5);
    wait(0.6f);
    save("05-boss");
    playTurn();
    waitForHit();
    save("06-grasp");
    waitForPlayer();
    playTurn();
    waitForPlayer();
    wait(0.6f);
    save("07-snuff-coming");
    playTurn();
    waitForDark();
    wait(0.15f);
    save("08-lamp-out");
    waitForPlayer();
    wait(0.6f);
    save("09-dark-turn");
    finishFight();
    waitForRunEnd();
    wait(1.0f);
    save("10-run-won");

    // A run that starts nearly beaten, to see a run lost.
    Tuning weak;
    weak.caverHealth = 5;
    game_ = Game(nullptr, 99u, weak);
    wait(1.4f);
    endTurn();
    waitForRunEnd();
    wait(1.0f);
    save("11-run-lost");
    saveTiming();
    return failures_;
}

void ShotScript::wait(float seconds)
{
    for (float t = 0.0f; t < seconds; t += frameTime) {
        SDL_PumpEvents();
        game_.update(frameTime);
        drawFrame();
        SDL_RenderPresent(renderer_);
    }
}

void ShotScript::waitForPlayer()
{
    for (int frame = 0; frame < 600; ++frame) {
        const Phase phase = game_.battle().phase();
        if (game_.waitingForPlayer() || phase == Phase::Won ||
            phase == Phase::Lost) {
            return;
        }
        wait(frameTime);
    }
}

void ShotScript::waitForHit()
{
    const FightStats before = game_.battle().stats();
    for (int frame = 0; frame < 600; ++frame) {
        const FightStats& now = game_.battle().stats();
        if (now.damageTaken + now.damageSoaked >
            before.damageTaken + before.damageSoaked) {
            return;
        }
        wait(frameTime);
    }
}

void ShotScript::waitForDark()
{
    for (int frame = 0; frame < 600 && game_.battle().light() > 0; ++frame) {
        wait(frameTime);
    }
}

void ShotScript::waitForOffer()
{
    for (int frame = 0; frame < 900 && !game_.choosingCard(); ++frame) {
        wait(frameTime);
    }
}

void ShotScript::waitForFight(int fight)
{
    for (int frame = 0; frame < 900; ++frame) {
        if (game_.run().fight() == fight && game_.waitingForPlayer()) {
            return;
        }
        wait(frameTime);
    }
}

void ShotScript::waitForRunEnd()
{
    for (int frame = 0; frame < 900 && !game_.runOver(); ++frame) {
        wait(frameTime);
    }
}

void ShotScript::drawFrame()
{
    const Uint64 start = SDL_GetPerformanceCounter();
    SDL_FRect area{};
    SDL_GetRenderLogicalPresentationRect(renderer_, &area);
    canvas_.setPixelScale(area.w > 0.0f ? area.w / 1280.0f : 1.0f);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer_);
    game_.draw(canvas_);
    canvas_.flush();
    const Uint64 ticks = SDL_GetPerformanceCounter() - start;
    drawTicks_ += ticks;
    slowestTicks_ = ticks > slowestTicks_ ? ticks : slowestTicks_;
    if (ticks > SDL_GetPerformanceFrequency() / 60) {
        ++slowFrames_;
    }
    ++frames_;
}

void ShotScript::save(const char* name)
{
    drawFrame();
    SDL_Surface* shot = SDL_RenderReadPixels(renderer_, nullptr);
    const std::string path = folder_ + "/" + name + ".png";
    if (shot == nullptr || !SDL_SavePNG(shot, path.c_str())) {
        SDL_Log("Couldn't save %s: %s", path.c_str(), SDL_GetError());
        ++failures_;
    }
    SDL_DestroySurface(shot);
    SDL_RenderPresent(renderer_);
}

void ShotScript::saveTiming()
{
    const double perMs =
        static_cast<double>(SDL_GetPerformanceFrequency()) / 1000.0;
    const double average =
        static_cast<double>(drawTicks_) / perMs / (frames_ > 0 ? frames_ : 1);
    const double slowest = static_cast<double>(slowestTicks_) / perMs;
    char text[200];
    SDL_snprintf(text, sizeof(text),
                 "%d frames drawn\naverage %.2f ms\nslowest %.2f ms\n"
                 "%d took longer than a 60 Hz frame\n",
                 frames_, average, slowest, slowFrames_);
    const std::string path = folder_ + "/timing.txt";
    SDL_SaveFile(path.c_str(), text, SDL_strlen(text));
}

int ShotScript::findCard(CardKind kind) const
{
    const Battle& battle = game_.battle();
    const int size = static_cast<int>(battle.hand().size());
    for (int i = 0; i < size; ++i) {
        if (battle.kindOf(battle.hand()[i]) == kind && battle.canPlay(i)) {
            return i;
        }
    }
    return -1;
}

int ShotScript::chooseCard() const
{
    const Battle& battle = game_.battle();
    const int trim = findCard(CardKind::TrimTheWick);
    if (trim >= 0) {
        return trim;
    }
    const int oil = findCard(CardKind::LampOil);
    if (oil >= 0 && battle.sight() != Sight::Clear) {
        return oil;
    }
    if (battle.caver().guard < incoming()) {
        for (const CardKind kind : {CardKind::Brace, CardKind::RopeLine}) {
            const int index = findCard(kind);
            if (index >= 0) {
                return index;
            }
        }
    }
    for (const CardKind kind : {CardKind::HeavyHammer, CardKind::BlindSwing,
                                CardKind::PickSwing, CardKind::RopeLine,
                                CardKind::Brace}) {
        const int index = findCard(kind);
        if (index >= 0) {
            return index;
        }
    }
    return -1;
}

int ShotScript::incoming() const
{
    const Battle& battle = game_.battle();
    int total = 0;
    for (int i = 0; i < static_cast<int>(battle.enemies().size()); ++i) {
        const Move move = battle.nextMove(i);
        if (battle.alive(i) && isHit(move.kind)) {
            const bool dark = battle.sight() == Sight::Dark;
            total += move.amount + (dark ? battle.tuning().darkDamage : 0);
        }
    }
    return total;
}

int ShotScript::weakest() const
{
    const Battle& battle = game_.battle();
    int best = -1;
    for (int i = 0; i < static_cast<int>(battle.enemies().size()); ++i) {
        const int health = battle.enemies()[i].body.health;
        if (battle.alive(i) &&
            (best < 0 || health < battle.enemies()[best].body.health)) {
            best = i;
        }
    }
    return best;
}

void ShotScript::playCard(int handIndex, int enemy)
{
    const SDL_FPoint card = game_.handCardSpot(handIndex);
    game_.pointAt(card.x, card.y);
    wait(0.15f);
    game_.clickAt(card.x, card.y);
    wait(0.1f);
    const SDL_FPoint target = game_.enemySpot(enemy < 0 ? 0 : enemy);
    game_.pointAt(target.x, target.y);
    wait(0.15f);
    game_.clickAt(target.x, target.y);
    wait(0.3f);
    waitForPlayer();
}

void ShotScript::playTurn()
{
    for (int index = chooseCard(); index >= 0 && fighting();
         index = chooseCard()) {
        playCard(index, weakest());
    }
    if (fighting()) {
        endTurn();
    }
}

void ShotScript::endTurn()
{
    const SDL_FPoint button = game_.endTurnSpot();
    game_.pointAt(button.x, button.y);
    wait(0.2f);
    game_.clickAt(button.x, button.y);
}

void ShotScript::finishFight()
{
    for (int turn = 0; turn < 30 && fighting(); ++turn) {
        playTurn();
        waitForPlayer();
    }
}

void ShotScript::pickOffer(int choice)
{
    const SDL_FPoint at = game_.offerSpot(choice);
    game_.pointAt(at.x, at.y);
    wait(0.1f);
    game_.clickAt(at.x, at.y);
}

bool ShotScript::fighting() const
{
    return game_.battle().phase() == Phase::PlayerTurn;
}

} // namespace

int runShots(SDL_Renderer* renderer, const char* folder)
{
    ShotScript script(renderer, folder);
    return script.run();
}
