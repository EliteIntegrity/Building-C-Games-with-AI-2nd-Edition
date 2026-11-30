#include "game.h"

#include "sound.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float pi = 3.14159265f;

// Where things stand on the 1280 by 720 screen.
constexpr SDL_FPoint caverFeet{300.0f, groundY};
constexpr SDL_FPoint drawSpot{88.0f, 648.0f};
constexpr SDL_FPoint discardSpot{1192.0f, 648.0f};
constexpr SDL_FPoint staminaSpot{98.0f, 526.0f};
constexpr SDL_FPoint lightSpot{40.0f, 40.0f};
constexpr SDL_FPoint swoopTarget{420.0f, 330.0f};
constexpr SDL_FRect endTurnBox{1062.0f, 500.0f, 160.0f, 50.0f};
constexpr SDL_FRect caverBox{230.0f, 280.0f, 150.0f, 180.0f};
constexpr SDL_FRect againBox{550.0f, 470.0f, 180.0f, 50.0f};
constexpr float handY = 628.0f;
constexpr float barY = 470.0f;
constexpr float pileScale = 0.42f;
constexpr float offerY = 410.0f;
constexpr float offerGap = 210.0f;
constexpr float offerScale = 1.1f;

// When an enemy's hit lands, in seconds into its move.
constexpr float strikeAt = 0.42f;

// How long one enemy's move takes on screen, in seconds.
constexpr float moveTime = 1.1f;

// Eases a value toward a target, closing most of the gap in 1/rate seconds.
float approach(float value, float target, float rate, float dt)
{
    return target + (value - target) * std::exp(-rate * dt);
}

// Clamps t to the range 0 to 1 and eases it in and out.
float smooth(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Whether a point is inside a rectangle.
bool inside(const SDL_FRect& r, float x, float y)
{
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

// Whether a point is within a distance of a center point.
bool within(SDL_FPoint center, float radius, float x, float y)
{
    return std::hypot(x - center.x, y - center.y) < radius;
}

// Whether a point falls on a card drawn at this place, angle and scale.
bool onCard(float cx, float cy, float angle, float scale, float x, float y)
{
    const float dx = x - cx;
    const float dy = y - cy;
    const float cs = std::cos(angle);
    const float sn = std::sin(angle);
    const float lx = (dx * cs + dy * sn) / scale;
    const float ly = (dy * cs - dx * sn) / scale;
    return std::fabs(lx) <= cardWidth * 0.5f &&
           std::fabs(ly) <= cardHeight * 0.5f;
}

// How far the Crawler has lunged during a bite: it rears back, strikes and
// slides home again.
float lungeAt(float t)
{
    if (t < 0.25f) {
        return -0.18f * smooth(t / 0.25f);
    }
    if (t < strikeAt) {
        return -0.18f + 1.18f * smooth((t - 0.25f) / (strikeAt - 0.25f));
    }
    return 1.0f - smooth((t - strikeAt) / 0.5f);
}

// Returns a point on the curve that starts at a, bends toward b and ends
// at d.
SDL_FPoint curvePoint(SDL_FPoint a, SDL_FPoint b, SDL_FPoint d, float t)
{
    const float u = 1.0f - t;
    return {u * u * a.x + 2.0f * u * t * b.x + t * t * d.x,
            u * u * a.y + 2.0f * u * t * b.y + t * t * d.y};
}

// The word for a move, as the enemy's plan shows it.
const char* moveName(MoveKind kind)
{
    switch (kind) {
    case MoveKind::Bite:
        return "BITE";
    case MoveKind::Hunker:
        return "HUNKER";
    case MoveKind::Swoop:
        return "SWOOP";
    case MoveKind::Grasp:
        return "GRASP";
    case MoveKind::Snuff:
        return "SNUFF";
    }
    return "";
}

// What one enemy, or several, are doing, such as "SWOOPS" or "SWOOP".
const char* moveVerb(MoveKind kind, bool several)
{
    switch (kind) {
    case MoveKind::Bite:
        return several ? "BITE" : "BITES";
    case MoveKind::Hunker:
        return several ? "HUNKER DOWN" : "HUNKERS DOWN";
    case MoveKind::Swoop:
        return several ? "SWOOP" : "SWOOPS";
    case MoveKind::Grasp:
        return several ? "GRASP" : "GRASPS";
    case MoveKind::Snuff:
        return several ? "PUT YOUR LAMP OUT" : "PUTS YOUR LAMP OUT";
    }
    return "";
}

// How a sentence names one or several enemies of a kind, such as "THE DRIP
// BATS"; a name like The Unlit already brings its own "The".
std::string called(EnemyKind kind, bool several)
{
    const std::string name =
        std::string(rulesFor(kind).name) + (several ? "S" : "");
    return name.starts_with("The ") ? name : "THE " + name;
}

} // namespace

Game::Game(Sound* sound, unsigned seed, const Tuning& tuning)
    : sound_(sound),
      tuning_(tuning),
      seed_(seed != 0 ? seed : std::random_device{}()),
      dice_(seed_ ^ 0x5bd1e995u),
      run_(seed_, tuning),
      battle_(run_.startFight()),
      cave_(makeCave(1234u))
{
    for (int i = 0; i < 70; ++i) {
        motes_.push_back({random(0.0f, 1280.0f), random(20.0f, 450.0f),
                          random(-7.0f, 7.0f), random(-4.0f, 2.0f),
                          random(0.8f, 2.2f), random(0.0f, 2.0f * pi)});
    }
    resetScreen();
}

void Game::handleEvent(const SDL_Event& event)
{
    switch (event.type) {
    case SDL_EVENT_MOUSE_MOTION:
        pointAt(event.motion.x, event.motion.y);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        clickAt(event.button.x, event.button.y,
                event.button.button == SDL_BUTTON_RIGHT);
        break;
    case SDL_EVENT_KEY_DOWN:
        if (!event.key.repeat) {
            pressKey(event.key.key);
        }
        break;
    default:
        break;
    }
}

void Game::pointAt(float x, float y)
{
    mouse_ = {x, y};
}

void Game::clickAt(float x, float y, bool right)
{
    pointAt(x, y);
    if (right) {
        if (selected_ >= 0) {
            selected_ = -1;
            sfx(Sfx::Select, 0.5f, 0.75f);
        }
        return;
    }
    if (stage_ == Stage::Choosing) {
        const int choice = offerAt(x, y);
        if (choice >= 0) {
            pickOffer(choice);
        }
        return;
    }
    if (stage_ == Stage::Lost || stage_ == Stage::Victory) {
        if (runOver() && inside(againBox, x, y)) {
            sfx(Sfx::Button);
            newRun();
        }
        return;
    }
    if (stage_ != Stage::Player) {
        return;
    }
    if (inside(endTurnBox, x, y)) {
        endTurn();
        return;
    }
    const int card = cardAt(x, y);
    if (card >= 0) {
        chooseCard(card);
    } else if (selected_ >= 0) {
        const int target = targetAt(selected_, x, y);
        if (target != noTarget) {
            playCard(selected_, target);
        } else {
            selected_ = -1;
            sfx(Sfx::Select, 0.5f, 0.75f);
        }
    }
}

void Game::pressKey(SDL_Keycode key)
{
    if (key == SDLK_ESCAPE) {
        if (selected_ >= 0) {
            selected_ = -1;
        } else {
            quit_ = true;
        }
    } else if (key == SDLK_R) {
        newRun();
    } else if (key == SDLK_M) {
        if (sound_ != nullptr) {
            sound_->toggleMute();
        }
    } else if (key >= SDLK_1 && key <= SDLK_9) {
        const auto index = static_cast<int>(key - SDLK_1);
        if (stage_ == Stage::Choosing) {
            if (index < static_cast<int>(offers_.size())) {
                pickOffer(index);
            }
        } else if (stage_ == Stage::Player &&
                   index < static_cast<int>(handOrder_.size())) {
            chooseCard(handOrder_[static_cast<size_t>(index)]);
        }
    } else if (stage_ == Stage::Player &&
               (key == SDLK_SPACE || key == SDLK_RETURN || key == SDLK_E)) {
        endTurn();
    }
}

void Game::update(float dt)
{
    time_ += dt;
    updateStage(dt);
    hovered_ = cardAt(mouse_.x, mouse_.y);
    updateCards(dt);
    updateLooks(dt);
    updateEffects(dt);
}

void Game::draw(Canvas& c)
{
    // The cave shakes when something lands hard; the cards don't.
    c.push();
    c.translate(std::sin(time_ * 83.0f) * shake_,
                std::cos(time_ * 71.0f) * shake_ * 0.7f);
    drawWorld(c);
    c.pop();
    drawHud(c);
    drawCards(c);
    drawAim(c);
    drawWords(c);
    drawTooltip(c);
    drawOffers(c);
    drawRunEnd(c);
}

bool Game::waitingForPlayer() const
{
    if (stage_ != Stage::Player) {
        return false;
    }
    for (const CardSprite& card : cards_) {
        if (!card.steps.empty()) {
            return false;
        }
    }
    return true;
}

bool Game::choosingCard() const
{
    return stage_ == Stage::Choosing && picked_ < 0 && stageTime_ > 0.5f;
}

bool Game::runOver() const
{
    const float wait = stage_ == Stage::Victory ? 0.6f : 1.6f;
    return (stage_ == Stage::Lost || stage_ == Stage::Victory) &&
           stageTime_ > wait;
}

SDL_FPoint Game::handCardSpot(int handIndex) const
{
    const std::vector<int>& hand = battle_.hand();
    if (handIndex < 0 || handIndex >= static_cast<int>(hand.size())) {
        return drawSpot;
    }
    const CardSprite& card = cards_[static_cast<size_t>(hand[handIndex])];
    return {card.restX, card.restY};
}

SDL_FPoint Game::enemySpot(int enemy) const
{
    const SDL_FRect& box = foes_[static_cast<size_t>(enemy)].box;
    return {box.x + box.w * 0.5f, box.y + box.h * 0.5f};
}

SDL_FPoint Game::endTurnSpot() const
{
    return {endTurnBox.x + endTurnBox.w * 0.5f,
            endTurnBox.y + endTurnBox.h * 0.5f};
}

SDL_FPoint Game::offerSpot(int choice) const
{
    return {640.0f + (static_cast<float>(choice) - 1.0f) * offerGap, offerY};
}

SDL_FPoint Game::againSpot() const
{
    return {againBox.x + againBox.w * 0.5f, againBox.y + againBox.h * 0.5f};
}

void Game::addStep(CardSprite& card, float at, Spot spot)
{
    auto place = card.steps.begin();
    while (place != card.steps.end() && place->at <= at) {
        ++place;
    }
    card.steps.insert(place, {at, spot});
}

void Game::updateBar(BarLook& look, const Fighter& fighter, float time,
                     float dt)
{
    const auto health = static_cast<float>(fighter.health);
    if (fighter.health < look.lastHealth) {
        look.holdUntil = time + 0.5f;
    }
    look.lastHealth = fighter.health;
    look.shown = approach(look.shown, health, 14.0f, dt);
    if (time > look.holdUntil) {
        look.trail = approach(look.trail, look.shown, 4.0f, dt);
    }
    look.trail = std::max(look.trail, look.shown);
    if (fighter.guard != look.lastGuard) {
        look.guardPop = 1.0f;
        look.lastGuard = fighter.guard;
    }
    look.guardPop = approach(look.guardPop, 0.0f, 6.0f, dt);
}

void Game::newRun()
{
    seed_ = seed_ * 747796405u + 2891336453u;
    run_ = Run(seed_, tuning_);
    startFight();
}

void Game::startFight()
{
    battle_ = run_.startFight();
    resetScreen();
}

void Game::resetScreen()
{
    cards_.assign(static_cast<size_t>(battle_.deckSize()), CardSprite{});
    for (CardSprite& card : cards_) {
        card.x = card.targetX = drawSpot.x;
        card.y = card.targetY = drawSpot.y;
        card.scale = card.targetScale = pileScale;
    }
    handOrder_.clear();
    floaters_.clear();
    particles_.clear();
    offers_.clear();
    stage_ = Stage::Player;
    stageTime_ = 0.0f;
    actor_ = -1;
    acted_ = false;
    picked_ = -1;
    selected_ = -1;
    hovered_ = -1;
    topDiscard_ = -1;
    schedule_ = time_ + 0.5f;
    shuffleSoundAt_ = -1.0f;
    caverBar_ = BarLook{};
    caverBar_.shown = caverBar_.trail =
        static_cast<float>(battle_.caver().health);
    caverBar_.lastHealth = battle_.caver().health;
    lightShown_ = 0.0f;
    lampFlare_ = 0.0f;
    lampDim_ = 0.15f;
    lampSputter_ = 0.0f;
    burnAge_ = 9.0f;
    burnPip_ = -1;
    swingAge_ = 9.0f;
    caverHurt_ = 0.0f;
    guardPulse_ = 0.0f;
    slashAge_ = 9.0f;
    shake_ = 0.0f;
    endTurnGlow_ = 0.0f;
    placeFoes();
    const SDL_FPoint lamp = lampSpot(caverPose());
    const SDL_FPoint target = lampTarget();
    beamAngle_ = std::atan2(target.y - lamp.y, target.x - lamp.x);
    takeMoves();
    const bool last = run_.fight() == run_.length();
    showBanner(foesName(), "FIGHT " + std::to_string(run_.fight()) + " OF " +
                               std::to_string(run_.length()) +
                               (last ? ": THE LAST" : ""));
}

void Game::placeFoes()
{
    foes_.clear();
    const std::vector<Enemy>& enemies = battle_.enemies();
    const int count = static_cast<int>(enemies.size());
    for (int i = 0; i < count; ++i) {
        Foe foe;
        const EnemyKind kind = enemies[static_cast<size_t>(i)].kind;
        if (kind == EnemyKind::PaleCrawler) {
            foe.home = {915.0f, groundY};
            foe.box = {720.0f, 236.0f, 380.0f, 236.0f};
            foe.intent = {930.0f, 206.0f};
            foe.barWidth = 200.0f;
        } else if (kind == EnemyKind::Unlit) {
            // The boss towers over the right of the cave.
            foe.home = {950.0f, groundY};
            foe.box = {790.0f, 150.0f, 320.0f, 300.0f};
            // Its plan sits beside its head, clear of the banners.
            foe.intent = {1080.0f, 160.0f};
            foe.barWidth = 260.0f;
        } else {
            // Bats hover in a loose line across the right of the cave.
            const float x =
                870.0f + (static_cast<float>(i) - (count - 1) * 0.5f) * 230.0f;
            const float y = i % 2 == 0 ? 312.0f : 272.0f;
            foe.home = {x, y};
            foe.box = {x - 78.0f, y - 62.0f, 156.0f, 112.0f};
            foe.intent = {x, y - 98.0f};
            foe.barWidth = 140.0f;
        }
        const int health = enemies[static_cast<size_t>(i)].body.health;
        foe.bar.shown = foe.bar.trail = static_cast<float>(health);
        foe.bar.lastHealth = health;
        foe.pop = 1.0f;
        foe.dripWait = random(0.5f, 2.5f);
        foes_.push_back(foe);
    }
}

void Game::takeMoves()
{
    bool shuffling = false;
    float shuffleStart = 0.0f;
    for (const CardMove& move : battle_.takeMoves()) {
        CardSprite& card = cards_[static_cast<size_t>(move.card)];
        if (move.played) {
            addStep(card, time_, Spot::Played);
            addStep(card, time_ + 0.34f, Spot::Discard);
            continue;
        }
        if (move.to == Pile::Draw) {
            // The whole discard pile flies back to the draw pile at once.
            if (!shuffling) {
                shuffling = true;
                shuffleStart = std::max(time_, schedule_);
                shuffleSoundAt_ = shuffleStart;
            }
            addStep(card, shuffleStart + random(0.0f, 0.12f), Spot::Draw);
            schedule_ = shuffleStart + 0.55f;
            continue;
        }
        shuffling = false;
        const float start = std::max(time_, schedule_);
        const bool toHand = move.to == Pile::Hand;
        addStep(card, start, toHand ? Spot::Hand : Spot::Discard);
        schedule_ = start + (toHand ? 0.085f : 0.05f);
    }
}

void Game::layoutHand()
{
    handOrder_.clear();
    for (const int card : battle_.hand()) {
        if (cards_[static_cast<size_t>(card)].spot == Spot::Hand) {
            handOrder_.push_back(card);
        }
    }
    // Cards sit just far enough apart that none hides another's words.
    const int count = static_cast<int>(handOrder_.size());
    const float gap = count > 1 ? std::min(150.0f, 640.0f / (count - 1)) : 0;
    const bool fighting = stage_ == Stage::Player ||
                          stage_ == Stage::Discarding ||
                          stage_ == Stage::Enemies;
    int focus = -1;
    for (int i = 0; i < count; ++i) {
        if (handOrder_[static_cast<size_t>(i)] == hovered_) {
            focus = i;
        }
    }
    for (int i = 0; i < count; ++i) {
        const int id = handOrder_[static_cast<size_t>(i)];
        CardSprite& card = cards_[static_cast<size_t>(id)];
        const float offset = i - (count - 1) * 0.5f;
        card.restX = 640.0f + offset * gap;
        card.restY = handY + offset * offset * 4.0f;
        card.restAngle = offset * 0.045f;
        card.targetX = card.restX;
        card.targetY = card.restY;
        card.targetAngle = card.restAngle;
        card.targetScale = 1.0f;
        // When the fight is over, the hand drops out of sight.
        if (!fighting) {
            card.targetY = 900.0f;
            continue;
        }
        // Cards beside the one under the pointer lean out of its way.
        if (focus >= 0 && i != focus) {
            const float away = i < focus ? -1.0f : 1.0f;
            const auto steps = static_cast<float>(std::abs(i - focus));
            card.targetX += away * 36.0f / steps;
        }
        if (id == selected_) {
            card.targetY = handY - 46.0f;
            card.targetAngle = 0.0f;
            card.targetScale = 1.1f;
        } else if (id == hovered_) {
            card.targetY = handY - 64.0f;
            card.targetAngle = 0.0f;
            card.targetScale = 1.2f;
        }
    }
}

void Game::updateCards(float dt)
{
    for (size_t id = 0; id < cards_.size(); ++id) {
        CardSprite& card = cards_[id];
        while (!card.steps.empty() && card.steps.front().at <= time_) {
            card.spot = card.steps.front().spot;
            card.steps.erase(card.steps.begin());
            if (card.spot == Spot::Hand) {
                sfx(Sfx::Draw, 0.55f, random(0.9f, 1.15f));
            } else if (card.spot == Spot::Discard) {
                topDiscard_ = static_cast<int>(id);
            }
        }
        card.wobble = std::max(0.0f, card.wobble - dt);
    }
    if (shuffleSoundAt_ >= 0.0f && time_ >= shuffleSoundAt_) {
        sfx(Sfx::Shuffle);
        shuffleSoundAt_ = -1.0f;
    }
    layoutHand();
    for (CardSprite& card : cards_) {
        if (card.spot == Spot::Draw || card.spot == Spot::Discard) {
            const SDL_FPoint pile =
                card.spot == Spot::Draw ? drawSpot : discardSpot;
            card.targetX = pile.x;
            card.targetY = pile.y;
            card.targetAngle = 0.0f;
            card.targetScale = pileScale;
        } else if (card.spot == Spot::Played) {
            card.targetX = card.playX;
            card.targetY = card.playY;
            card.targetAngle = 0.0f;
            card.targetScale = 0.75f;
        }
        card.x = approach(card.x, card.targetX, 13.0f, dt);
        card.y = approach(card.y, card.targetY, 13.0f, dt);
        card.angle = approach(card.angle, card.targetAngle, 13.0f, dt);
        card.scale = approach(card.scale, card.targetScale, 13.0f, dt);
    }
}

void Game::updateStage(float dt)
{
    stageTime_ += dt;
    switch (stage_) {
    case Stage::Discarding:
        if (time_ >= schedule_ + 0.3f) {
            beginEnemyTurn();
        }
        break;
    case Stage::Enemies: {
        // Each living enemy takes its move in turn; hits land, and the lamp
        // goes out, at the end of a reach.
        const bool reaches =
            isHit(actorMove_.kind) || actorMove_.kind == MoveKind::Snuff;
        const float actAt = reaches ? strikeAt : 0.3f;
        if (!acted_ && stageTime_ >= actAt) {
            acted_ = true;
            resolveEnemy();
        }
        if (stageTime_ < moveTime) {
            break;
        }
        if (battle_.phase() == Phase::Lost) {
            stage_ = Stage::Lost;
            stageTime_ = 0.0f;
            run_.endFight(battle_);
            sfx(Sfx::Lose, 0.9f);
            break;
        }
        const int next = nextActor(actor_);
        if (next >= 0) {
            actor_ = next;
            actorMove_ = battle_.nextMove(next);
            acted_ = false;
            stageTime_ = 0.0f;
            if (actorMove_.kind == MoveKind::Swoop) {
                sfx(Sfx::Swoop, 0.9f, random(0.95f, 1.08f));
            }
        } else {
            beginPlayerTurn();
        }
        break;
    }
    case Stage::Won:
        // After the last fight the run is won; before it, a card is chosen.
        if (stageTime_ >= 1.5f) {
            stageTime_ = 0.0f;
            if (run_.won()) {
                stage_ = Stage::Victory;
                sfx(Sfx::Win);
            } else {
                stage_ = Stage::Choosing;
                offers_ = run_.offerCards();
                picked_ = -1;
            }
        }
        break;
    case Stage::Choosing:
        if (picked_ >= 0 && stageTime_ >= pickedAt_ + 0.9f) {
            startFight();
        }
        break;
    case Stage::Player:
    case Stage::Lost:
    case Stage::Victory:
        break;
    }
}

void Game::updateLooks(float dt)
{
    updateBar(caverBar_, battle_.caver(), time_, dt);
    for (size_t i = 0; i < foes_.size(); ++i) {
        Foe& foe = foes_[i];
        const Enemy& enemy = battle_.enemies()[i];
        updateBar(foe.bar, enemy.body, time_, dt);
        foe.flash = approach(foe.flash, 0.0f, 10.0f, dt);
        foe.flinch = approach(foe.flinch, 0.0f, 7.0f, dt);
        foe.hunker =
            approach(foe.hunker, enemy.body.guard > 0 ? 1.0f : 0.0f, 6.0f, dt);
        foe.anger = approach(foe.anger, enemy.angry ? 1.0f : 0.0f, 4.0f, dt);
        foe.pop = approach(foe.pop, 0.0f, 4.0f, dt);
        if (enemy.body.health <= 0) {
            foe.death = std::min(1.0f, foe.death + dt / 1.1f);
        }
    }
    lightShown_ =
        approach(lightShown_, static_cast<float>(battle_.light()), 3.0f, dt);
    lampFlare_ = approach(lampFlare_, 0.0f, 2.5f, dt);
    lampSputter_ = approach(lampSputter_, 0.0f, 2.5f, dt);
    burnAge_ += dt;
    const bool lost = stage_ == Stage::Lost;
    lampDim_ = approach(lampDim_, lost ? 0.06f : 1.0f, lost ? 1.1f : 2.0f, dt);
    // The headlamp turns smoothly toward whatever it should light.
    const SDL_FPoint lamp = lampSpot(caverPose());
    const SDL_FPoint target = lampTarget();
    beamAngle_ = approach(
        beamAngle_, std::atan2(target.y - lamp.y, target.x - lamp.x), 6.0f, dt);
    swingAge_ += dt;
    slashAge_ += dt;
    caverHurt_ = approach(caverHurt_, 0.0f, 4.0f, dt);
    guardPulse_ = approach(guardPulse_, 0.0f, 3.0f, dt);
    shake_ = approach(shake_, 0.0f, 9.0f, dt);
    const bool stuck = stage_ == Stage::Player && !anyPlayable();
    endTurnGlow_ = approach(endTurnGlow_, stuck ? 1.0f : 0.0f, 5.0f, dt);
    bannerAge_ += dt;
}

void Game::updateEffects(float dt)
{
    for (Floater& f : floaters_) {
        f.age += dt;
        f.y -= 34.0f * dt * (1.0f - f.age / f.life);
    }
    // This test says whether a floater has faded away and can go.
    std::erase_if(floaters_, [](const Floater& f) { return f.age >= f.life; });
    for (Particle& p : particles_) {
        p.age += dt;
        p.vy += p.gravity * dt;
        p.vx *= std::exp(-1.5f * dt);
        p.x += p.vx * dt;
        p.y += p.vy * dt;
    }
    // This test says whether a particle has burned out and can go.
    std::erase_if(particles_,
                  [](const Particle& p) { return p.age >= p.life; });

    // Dust drifts slowly through the light and wraps around the cave.
    for (Mote& m : motes_) {
        m.x += (m.vx + std::sin(time_ * 0.6f + m.phase) * 5.0f) * dt;
        m.y += (m.vy + std::cos(time_ * 0.45f + m.phase) * 3.0f) * dt;
        if (m.x < -10.0f) {
            m.x += 1300.0f;
        } else if (m.x > 1290.0f) {
            m.x -= 1300.0f;
        }
        if (m.y < 10.0f) {
            m.y += 440.0f;
        } else if (m.y > 455.0f) {
            m.y -= 440.0f;
        }
    }

    // Drip Bats are wet from the cave roof, and now and then they drip.
    for (size_t i = 0; i < foes_.size(); ++i) {
        Foe& foe = foes_[i];
        const int index = static_cast<int>(i);
        if (battle_.enemies()[i].kind != EnemyKind::DripBat ||
            !battle_.alive(index)) {
            continue;
        }
        foe.dripWait -= dt;
        if (foe.dripWait <= 0.0f) {
            foe.dripWait = random(1.2f, 3.0f);
            const BatPose pose = batPose(index);
            const float drop = std::max(10.0f, groundY - pose.y - 22.0f);
            particles_.push_back({pose.x + random(-6.0f, 6.0f),
                                  pose.y + 22.0f, 0.0f, 30.0f,
                                  random(1.1f, 1.6f),
                                  std::sqrt(2.0f * drop / 900.0f), 900.0f,
                                  rgb(190, 210, 235, 0.8f), Look::Glint});
        }
    }

    // Now and then a drop swells on a stalactite, falls and splashes.
    Drip& d = drip_;
    d.rippleAge += dt;
    if (!d.active) {
        d.wait -= dt;
        if (d.wait <= 0.0f && !cave_.stalactites.empty()) {
            const auto count = cave_.stalactites.size();
            const auto pick =
                static_cast<size_t>(random(0.0f, static_cast<float>(count)));
            const Spike& s = cave_.stalactites[std::min(pick, count - 1)];
            d = Drip{};
            d.active = true;
            d.x = s.x + s.lean;
            d.y = s.length;
        }
    } else if (d.grow < 1.0f) {
        d.grow = std::min(1.0f, d.grow + dt / 1.2f);
    } else {
        d.vy += 1300.0f * dt;
        d.y += d.vy * dt;
        if (d.y >= groundY + 6.0f) {
            d.active = false;
            d.wait = random(2.5f, 6.0f);
            d.rippleX = d.x;
            d.rippleY = groundY + 6.0f;
            d.rippleAge = 0.0f;
            for (int i = 0; i < 5; ++i) {
                particles_.push_back(
                    {d.x, groundY + 4.0f, random(-50.0f, 50.0f),
                     random(-150.0f, -70.0f), random(1.0f, 1.8f),
                     random(0.25f, 0.45f), 700.0f, rgb(190, 210, 235, 0.8f),
                     Look::Glint});
            }
            sfx(Sfx::Drip, 0.5f, random(0.85f, 1.2f));
        }
    }
}

void Game::beginEnemyTurn()
{
    actor_ = nextActor(-1);
    if (actor_ < 0) {
        beginPlayerTurn();
        return;
    }
    stage_ = Stage::Enemies;
    stageTime_ = 0.0f;
    acted_ = false;
    actorMove_ = battle_.nextMove(actor_);
    showBanner(enemyTurnWords(), "");
    // A swoop's sound starts with the dive; its scratch lands with the hit.
    if (actorMove_.kind == MoveKind::Swoop) {
        sfx(Sfx::Swoop, 0.9f, random(0.95f, 1.08f));
    }
}

int Game::nextActor(int after) const
{
    const int count = static_cast<int>(foes_.size());
    for (int i = after + 1; i < count; ++i) {
        if (battle_.alive(i)) {
            return i;
        }
    }
    return -1;
}

void Game::resolveEnemy()
{
    const Move move = actorMove_;
    Foe& foe = foes_[static_cast<size_t>(actor_)];
    const Hit hit = battle_.enemyMove(actor_);
    foe.pop = 1.0f;
    if (move.kind == MoveKind::Snuff) {
        // The lamp goes out with a puff of smoke, and every plan with it.
        const SDL_FPoint lamp = lampSpot(caverPose());
        lampSputter_ = 1.0f;
        lampFlare_ = 0.0f;
        lightShown_ = std::min(lightShown_, 1.0f);
        shake_ = std::max(shake_, 6.0f);
        floatText("LAMP OUT", lamp.x + 10.0f, lamp.y - 50.0f, 18.0f,
                  rgb(255, 120, 96));
        burst(lamp.x, lamp.y - 4.0f, 24, rgb(90, 84, 80, 0.6f), 70.0f,
              -50.0f, Look::Dust);
        for (Foe& other : foes_) {
            other.pop = 1.0f;
        }
        sfx(Sfx::Snuff);
        return;
    }
    if (!isHit(move.kind)) {
        sfx(Sfx::Hunker);
        floatText("+" + std::to_string(move.amount) + " GUARD", foe.home.x,
                  280.0f, 18.0f, rgb(150, 196, 255));
        return;
    }
    if (move.kind == MoveKind::Bite) {
        sfx(Sfx::Bite, 1.0f, random(0.95f, 1.05f));
    } else if (move.kind == MoveKind::Grasp) {
        sfx(Sfx::Bite, 1.0f, random(0.55f, 0.62f));
        sfx(Sfx::Hunker, 0.6f, 0.7f);
    }
    if (hit.dark) {
        floatText("+" + std::to_string(tuning_.darkDamage) + " IN THE DARK",
                  caverFeet.x + 10.0f, caverFeet.y - 240.0f, 14.0f,
                  rgb(255, 140, 96));
    }
    if (hit.lost > 0) {
        caverHurt_ = 1.0f;
        shake_ = std::max(shake_, hit.dark ? 13.0f : 10.0f);
        floatText("-" + std::to_string(hit.lost), caverFeet.x + 10.0f,
                  caverFeet.y - 195.0f, 34.0f, rgb(255, 96, 76));
        burst(caverFeet.x + 30.0f, caverFeet.y - 100.0f, 14,
              rgb(120, 110, 100, 0.8f), 180.0f, 400.0f, Look::Dust);
    }
    if (hit.soaked > 0) {
        shake_ = std::max(shake_, 4.0f);
        floatText(std::to_string(hit.soaked) + " SOAKED", caverFeet.x + 130.0f,
                  caverFeet.y - 150.0f, 15.0f, rgb(150, 196, 255));
        burst(caverFeet.x + 76.0f, caverFeet.y - 90.0f, 14,
              rgb(140, 190, 255), 240.0f, 400.0f, Look::Spark);
    }
}

void Game::beginPlayerTurn()
{
    const int lightBefore = battle_.light();
    battle_.startTurn();
    takeMoves();
    stage_ = Stage::Player;
    stageTime_ = 0.0f;
    actor_ = -1;
    std::string sub = "TURN " + std::to_string(battle_.turn());
    const bool burned = battle_.light() < lightBefore;
    if (burned) {
        burnLamp();
    }
    if (battle_.sight() == Sight::Dark) {
        sub += ": YOU'RE IN THE DARK";
    } else if (burned && battle_.sight() == Sight::Dim) {
        sub += ": YOUR LAMP BURNS LOW";
    }
    showBanner("YOUR TURN", sub);
}

int Game::cardAt(float x, float y) const
{
    if (stage_ != Stage::Player) {
        return -1;
    }
    // A raised card sits on top of the others.
    for (const int id : {selected_, hovered_}) {
        if (id < 0) {
            continue;
        }
        const CardSprite& card = cards_[static_cast<size_t>(id)];
        if (card.spot == Spot::Hand &&
            (onCard(card.x, card.y, card.angle, card.scale, x, y) ||
             onCard(card.restX, card.restY, card.restAngle, 1.0f, x, y))) {
            return id;
        }
    }
    for (auto it = handOrder_.rbegin(); it != handOrder_.rend(); ++it) {
        const CardSprite& card = cards_[static_cast<size_t>(*it)];
        if (onCard(card.restX, card.restY, card.restAngle, 1.0f, x, y)) {
            return *it;
        }
    }
    return -1;
}

int Game::enemyAt(float x, float y) const
{
    // Where boxes overlap, the enemy nearest the point wins.
    int best = -1;
    float nearest = 1e9f;
    for (int i = 0; i < static_cast<int>(foes_.size()); ++i) {
        const SDL_FRect& box = foes_[static_cast<size_t>(i)].box;
        if (!battle_.alive(i) || !inside(box, x, y)) {
            continue;
        }
        const float distance =
            std::hypot(x - box.x - box.w * 0.5f, y - box.y - box.h * 0.5f);
        if (distance < nearest) {
            nearest = distance;
            best = i;
        }
    }
    return best;
}

int Game::targetAt(int card, float x, float y) const
{
    const int enemy = enemyAt(x, y);
    if (enemy >= 0) {
        return enemy;
    }
    // A card that doesn't hurt anyone can also be played on the caver.
    if (!isAttack(battle_.kindOf(card)) && inside(caverBox, x, y)) {
        return caverTarget;
    }
    return noTarget;
}

void Game::chooseCard(int card)
{
    if (card == selected_) {
        selected_ = -1;
        sfx(Sfx::Select, 0.5f, 0.75f);
    } else if (battle_.canPlay(handIndexOf(card))) {
        selected_ = card;
        sfx(Sfx::Select);
    } else {
        CardSprite& sprite = cards_[static_cast<size_t>(card)];
        sprite.wobble = 0.35f;
        floatText("NOT ENOUGH STAMINA", sprite.restX, handY - 150.0f, 13.0f,
                  rgb(255, 150, 130));
        sfx(Sfx::Deny);
    }
}

void Game::playCard(int card, int target)
{
    const int index = handIndexOf(card);
    if (!battle_.canPlay(index)) {
        return;
    }
    const CardKind kind = battle_.kindOf(card);
    const CardRules& rules = rulesFor(kind);
    const bool attack = isAttack(kind);
    if (attack && !battle_.alive(target)) {
        return;
    }
    // The card pauses in the air between the fighters, clear of both.
    CardSprite& sprite = cards_[static_cast<size_t>(card)];
    sprite.playX = target >= 0 ? 590.0f : 470.0f;
    sprite.playY = 250.0f;
    const Sight sightBefore = battle_.sight();
    const bool inDark = sightBefore == Sight::Dark && rules.damageInDark > 0;
    std::vector<bool> angryBefore;
    for (const Enemy& enemy : battle_.enemies()) {
        angryBefore.push_back(enemy.angry);
    }
    const Hit hit = battle_.play(index, target);
    selected_ = -1;
    takeMoves();

    // More light can bring the enemies' plans back into view.
    if (battle_.sight() != sightBefore) {
        for (Foe& foe : foes_) {
            foe.pop = 1.0f;
        }
    }
    if (attack) {
        Foe& foe = foes_[static_cast<size_t>(target)];
        const bool heavy = battle_.damageOf(kind) >= 10;
        swingAge_ = 0.0f;
        slashAge_ = 0.0f;
        slashAt_ = foePoint(target);
        foe.flash = 1.0f;
        foe.flinch = 1.0f;
        shake_ = std::max(shake_, heavy ? 10.0f : 5.0f);
        burst(slashAt_.x + 10.0f, slashAt_.y - 10.0f, heavy ? 30 : 18,
              rgb(255, 214, 150), heavy ? 460.0f : 360.0f, 700.0f,
              Look::Spark);
        const SDL_FPoint words{enemySpot(target).x - 20.0f,
                               enemySpot(target).y - 60.0f};
        if (hit.lost > 0) {
            floatText("-" + std::to_string(hit.lost), words.x, words.y,
                      heavy ? 44.0f : 34.0f, rgb(255, 96, 76));
        }
        if (hit.soaked > 0) {
            floatText(std::to_string(hit.soaked) + " SOAKED", words.x + 80.0f,
                      words.y + 30.0f, 15.0f, rgb(150, 196, 255));
        }
        if (inDark) {
            floatText("IN THE DARK!", words.x, words.y - 40.0f, 15.0f,
                      rgb(196, 170, 255));
        }
        sfx(Sfx::Pick, 1.0f, heavy ? 0.75f : random(0.94f, 1.06f));
        if (!battle_.alive(target)) {
            burst(slashAt_.x, slashAt_.y, 24, rgb(150, 140, 130, 0.7f),
                  160.0f, 120.0f, Look::Dust);
        }
    }
    if (rules.guard > 0) {
        guardPulse_ = 1.0f;
        floatText("+" + std::to_string(rules.guard) + " GUARD",
                  caverFeet.x + 20.0f, caverFeet.y - 205.0f, 18.0f,
                  rgb(150, 196, 255));
        burst(caverFeet.x + 70.0f, caverFeet.y - 90.0f, 16,
              rgb(130, 180, 255), 110.0f, -30.0f, Look::Glint);
        sfx(Sfx::Brace);
    }
    if (rules.light > 0) {
        lampFlare_ = 1.0f;
        const SDL_FPoint lamp = lampSpot(caverPose());
        floatText("+" + std::to_string(rules.light) + " LIGHT", lamp.x + 10.0f,
                  lamp.y - 50.0f, 18.0f, rgb(255, 210, 120));
        burst(lamp.x, lamp.y, 18, rgb(255, 200, 110), 150.0f, -60.0f,
              Look::Spark);
        sfx(Sfx::Wick);
    }
    // An enemy that has just lost a friend shows its anger.
    for (size_t i = 0; i < foes_.size(); ++i) {
        const Enemy& enemy = battle_.enemies()[i];
        if (enemy.angry && !angryBefore[i]) {
            foes_[i].pop = 1.0f;
            floatText("ANGRY: +" +
                          std::to_string(rulesFor(enemy.kind).angerDamage),
                      foes_[i].home.x, foes_[i].home.y + 50.0f, 17.0f,
                      rgb(255, 110, 80));
            sfx(Sfx::Screech, 0.8f);
        }
    }
    if (battle_.phase() == Phase::Won) {
        stage_ = Stage::Won;
        stageTime_ = 0.0f;
        run_.endFight(battle_);
        sfx(Sfx::Win, 0.9f);
    }
}

void Game::endTurn()
{
    if (stage_ != Stage::Player || battle_.phase() != Phase::PlayerTurn) {
        return;
    }
    selected_ = -1;
    battle_.endTurn();
    takeMoves();
    stage_ = Stage::Discarding;
    stageTime_ = 0.0f;
    sfx(Sfx::Button);
}

void Game::pickOffer(int choice)
{
    if (stage_ != Stage::Choosing || picked_ >= 0 || choice < 0 ||
        choice >= static_cast<int>(offers_.size())) {
        return;
    }
    picked_ = choice;
    pickedAt_ = stageTime_;
    run_.addCard(offers_[static_cast<size_t>(choice)]);
    sfx(Sfx::Select);
    sfx(Sfx::Shuffle, 0.7f);
}

int Game::offerAt(float x, float y) const
{
    if (!choosingCard()) {
        return -1;
    }
    for (int i = 0; i < static_cast<int>(offers_.size()); ++i) {
        const SDL_FPoint at = offerSpot(i);
        if (onCard(at.x, at.y, 0.0f, offerScale, x, y)) {
            return i;
        }
    }
    return -1;
}

bool Game::anyPlayable() const
{
    const int size = static_cast<int>(battle_.hand().size());
    for (int i = 0; i < size; ++i) {
        if (battle_.canPlay(i)) {
            return true;
        }
    }
    return false;
}

int Game::handIndexOf(int card) const
{
    const std::vector<int>& hand = battle_.hand();
    const auto found = std::find(hand.begin(), hand.end(), card);
    return found == hand.end() ? -1 : static_cast<int>(found - hand.begin());
}

int Game::countAt(Spot spot) const
{
    int count = 0;
    for (const CardSprite& card : cards_) {
        if (card.spot == spot) {
            ++count;
        }
    }
    return count;
}

float Game::random(float lo, float hi)
{
    return std::uniform_real_distribution<float>(lo, hi)(dice_);
}

void Game::sfx(Sfx effect, float volume, float pitch)
{
    if (sound_ != nullptr) {
        sound_->play(effect, volume, pitch);
    }
}

void Game::floatText(const std::string& text, float x, float y, float size,
                     Color color)
{
    floaters_.push_back({text, x, y, size, color});
}

void Game::burst(float x, float y, int count, Color color, float speed,
                 float gravity, Look look)
{
    for (int i = 0; i < count; ++i) {
        const float angle = random(0.0f, 2.0f * pi);
        const float pace = speed * random(0.3f, 1.0f);
        particles_.push_back({x, y, std::cos(angle) * pace,
                              std::sin(angle) * pace - speed * 0.3f,
                              random(1.2f, 2.6f), random(0.35f, 0.75f),
                              gravity, color, look});
    }
}

void Game::showBanner(const std::string& text, const std::string& sub)
{
    bannerText_ = text;
    bannerSub_ = sub;
    bannerAge_ = 0.0f;
}

void Game::burnLamp()
{
    lampSputter_ = 1.0f;
    burnPip_ = battle_.light();
    burnAge_ = 0.0f;
    const SDL_FPoint lamp = lampSpot(caverPose());
    floatText("-" + std::to_string(tuning_.lightBurn) + " LIGHT",
              lamp.x + 10.0f, lamp.y - 50.0f, 16.0f, rgb(255, 150, 96));
    burst(lamp.x, lamp.y - 4.0f, 10, rgb(120, 110, 100, 0.5f), 50.0f, -40.0f,
          Look::Dust);
    sfx(Sfx::Sputter, 0.8f);
}

float Game::lampLevel() const
{
    // Past 8 Light the lamp can't look any brighter.
    return std::min(lightShown_, 8.0f);
}

CaverPose Game::caverPose() const
{
    const float t = swingAge_;
    const float swing =
        t < 0.07f ? smooth(t / 0.07f) : 1.0f - smooth((t - 0.07f) / 0.4f);
    return {caverFeet.x + swing * 26.0f - caverHurt_ * 12.0f, caverFeet.y,
            time_, swing, caverHurt_};
}

CrawlerPose Game::crawlerPose(int index) const
{
    const Foe& foe = foes_[static_cast<size_t>(index)];
    CrawlerPose pose{};
    pose.x = foe.home.x;
    pose.y = foe.home.y;
    pose.time = time_;
    if (stage_ == Stage::Enemies && actor_ == index &&
        isHit(actorMove_.kind)) {
        const float t = stageTime_;
        pose.lunge = lungeAt(t);
        pose.jaw = t < strikeAt ? smooth(t / 0.3f)
                                : 1.0f - smooth((t - strikeAt) / 0.06f);
    } else {
        pose.jaw = 0.15f + 0.15f * std::sin(time_ * 1.7f);
    }
    pose.hunker = foe.hunker;
    pose.guard = foe.hunker;
    pose.flash = foe.flash;
    pose.flinch = foe.flinch;
    pose.death = smooth(foe.death);
    pose.light = foeLight();
    return pose;
}

BatPose Game::batPose(int index) const
{
    const Foe& foe = foes_[static_cast<size_t>(index)];
    const float fall = smooth(foe.death);
    const auto phase = static_cast<float>(index);
    BatPose pose{};
    // A living bat bobs and drifts about its spot.
    SDL_FPoint at{
        foe.home.x + std::sin(time_ * 0.9f + phase * 2.3f) * 10.0f * (1 - fall),
        foe.home.y + std::sin(time_ * 2.6f + phase * 1.7f) * 7.0f * (1 - fall)};
    float tilt = std::sin(time_ * 1.7f + phase) * 0.08f;
    // On its move it dives at the caver along a dipping curve, strikes and
    // climbs back.
    if (stage_ == Stage::Enemies && actor_ == index) {
        const float t = stageTime_;
        const float out = t < strikeAt ? smooth(t / strikeAt)
                                       : 1.0f - smooth((t - strikeAt) / 0.55f);
        const SDL_FPoint dip{(at.x + swoopTarget.x) * 0.5f,
                             std::max(at.y, swoopTarget.y) + 70.0f};
        at = curvePoint(at, dip, swoopTarget, out);
        tilt = -0.45f * out;
        pose.fangs = out > 0.3f;
    }
    // A dead bat drops to the floor.
    at.y += (groundY - 14.0f - at.y) * fall;
    pose.x = at.x + foe.flinch * 12.0f;
    pose.y = at.y;
    pose.time = time_ + phase * 0.37f;
    pose.tilt = tilt;
    pose.flash = foe.flash;
    pose.death = fall;
    pose.light = foeLight();
    pose.anger = foe.anger;
    return pose;
}

UnlitPose Game::unlitPose(int index) const
{
    const Foe& foe = foes_[static_cast<size_t>(index)];
    UnlitPose pose{};
    pose.x = foe.home.x;
    pose.y = foe.home.y;
    pose.time = time_;
    // On its move its arm stretches across the cave: to the caver for a
    // grasp, or to the lamp to put it out.
    if (stage_ == Stage::Enemies && actor_ == index) {
        const float t = stageTime_;
        const float out = t < strikeAt ? smooth(t / strikeAt)
                                       : 1.0f - smooth((t - strikeAt) / 0.5f);
        const CaverPose caver = caverPose();
        if (actorMove_.kind == MoveKind::Snuff) {
            pose.clench = out;
            pose.grab = lampSpot(caver);
        } else {
            pose.reach = out;
            pose.grab = {caver.x + 40.0f, caver.y - 110.0f};
        }
    }
    pose.flash = foe.flash;
    pose.flinch = foe.flinch;
    pose.death = smooth(foe.death);
    pose.light = foeLight();
    return pose;
}

SDL_FPoint Game::foePoint(int index) const
{
    switch (battle_.enemies()[static_cast<size_t>(index)].kind) {
    case EnemyKind::PaleCrawler:
        return crawlerHead(crawlerPose(index));
    case EnemyKind::Unlit:
        return unlitFace(unlitPose(index));
    case EnemyKind::DripBat:
        break;
    }
    const BatPose pose = batPose(index);
    return {pose.x, pose.y};
}

SDL_FPoint Game::lampTarget() const
{
    // The lamp follows the enemy on the move, then the one being aimed at,
    // then the first one still standing.
    if (stage_ == Stage::Enemies && battle_.alive(actor_)) {
        return foePoint(actor_);
    }
    if (selected_ >= 0) {
        const int enemy = enemyAt(mouse_.x, mouse_.y);
        if (enemy >= 0) {
            return foePoint(enemy);
        }
    }
    for (int i = 0; i < static_cast<int>(foes_.size()); ++i) {
        if (battle_.alive(i)) {
            return foePoint(i);
        }
    }
    return {900.0f, 330.0f};
}

float Game::lampPower() const
{
    const float flicker = 1.0f + 0.035f * std::sin(time_ * 9.1f) +
                          0.025f * std::sin(time_ * 15.7f + 1.3f) +
                          0.02f * std::sin(time_ * 4.3f);
    // When the lamp burns down, it sputters for a moment.
    const float sputter =
        1.0f - 0.5f * lampSputter_ * (0.5f + 0.5f * std::sin(time_ * 37.0f));
    return lampDim_ * flicker * sputter;
}

float Game::foeLight() const
{
    // In the dark the enemies are little more than pale shapes.
    return (0.3f + 0.11f * lampLevel() + 0.25f * lampFlare_) *
           std::max(lampDim_, 0.3f);
}

std::string Game::hint() const
{
    if (stage_ != Stage::Player || selected_ >= 0) {
        return "";
    }
    if (battle_.hand().empty() && waitingForPlayer()) {
        return "NO CARDS LEFT: END YOUR TURN";
    }
    if (!battle_.hand().empty() && !anyPlayable()) {
        return "OUT OF STAMINA: END YOUR TURN";
    }
    if (run_.fight() == 1 && battle_.turn() == 1 &&
        battle_.stats().cardsPlayed == 0) {
        return "CLICK A CARD, THEN CLICK AN ENEMY";
    }
    return "";
}

std::string Game::tooltip() const
{
    if (stage_ == Stage::Won || stage_ == Stage::Choosing ||
        stage_ == Stage::Lost || stage_ == Stage::Victory) {
        return "";
    }
    const float x = mouse_.x;
    const float y = mouse_.y;
    for (int i = 0; i < static_cast<int>(foes_.size()); ++i) {
        const Foe& foe = foes_[static_cast<size_t>(i)];
        if (!battle_.alive(i)) {
            continue;
        }
        if (within(foe.intent, 36.0f, x, y)) {
            return intentHelp(i);
        }
        const SDL_FPoint badge{foe.home.x - foe.barWidth * 0.5f - 6.0f,
                               barY + 9.0f};
        if (battle_.enemies()[static_cast<size_t>(i)].body.guard > 0 &&
            within(badge, 18.0f, x, y)) {
            return "ITS GUARD SOAKS UP YOUR DAMAGE UNTIL ITS NEXT TURN.";
        }
    }
    const SDL_FPoint caverGuard{caverFeet.x - 106.0f, barY + 9.0f};
    if (battle_.caver().guard > 0 && within(caverGuard, 18.0f, x, y)) {
        return "GUARD SOAKS UP DAMAGE UNTIL YOUR NEXT TURN.";
    }
    if (within(staminaSpot, 40.0f, x, y)) {
        return "STAMINA PAYS FOR CARDS. YOU GET " +
               std::to_string(tuning_.staminaPerTurn) +
               " AT THE START OF EACH TURN.";
    }
    if (x < 300.0f && y < 100.0f) {
        const Tuning& t = tuning_;
        return "YOUR LAMP STARTS EACH FIGHT AT " +
               std::to_string(t.startingLight) + " LIGHT AND BURNS DOWN " +
               std::to_string(t.lightBurn) +
               " AT THE START OF EACH TURN. AT " +
               std::to_string(t.dimLight) +
               " OR LESS YOU SEE ONLY WHAT KIND OF MOVE EACH ENEMY PLANS. "
               "AT 0 YOU SEE NOTHING, AND THEIR HITS DO " +
               std::to_string(t.darkDamage) + " MORE DAMAGE.";
    }
    if (within(drawSpot, 50.0f, x, y)) {
        // The whole deck, counted by kind, in the order cards first appear.
        std::vector<CardKind> kinds;
        for (const CardKind kind : run_.deck()) {
            if (std::find(kinds.begin(), kinds.end(), kind) == kinds.end()) {
                kinds.push_back(kind);
            }
        }
        std::string deck = "YOUR DECK:";
        for (size_t i = 0; i < kinds.size(); ++i) {
            const auto count = std::count(run_.deck().begin(),
                                          run_.deck().end(), kinds[i]);
            deck += std::string(i == 0 ? " " : ", ") + std::to_string(count) +
                    " " + rulesFor(kinds[i]).name;
        }
        return deck + ".\nDRAW PILE: " + std::to_string(countAt(Spot::Draw)) +
               " CARDS. WHEN IT RUNS OUT, THE DISCARD PILE IS SHUFFLED IN.";
    }
    if (within(discardSpot, 50.0f, x, y)) {
        return "DISCARD PILE: " + std::to_string(countAt(Spot::Discard)) +
               " CARDS.";
    }
    return "";
}

std::string Game::intentHelp(int index) const
{
    const Enemy& enemy = battle_.enemies()[static_cast<size_t>(index)];
    const EnemyRules& rules = rulesFor(enemy.kind);
    const std::string anger =
        enemy.angry ? " IT'S ANGRY, SO ITS HITS ARE " +
                          std::to_string(rules.angerDamage) + " HARDER."
                    : "";
    const std::string who = std::string(rules.name).starts_with("The ")
                                ? std::string(rules.name)
                                : std::string("THIS ") + rules.name;
    if (battle_.sight() == Sight::Dark) {
        return "IN THE DARK YOU CAN'T SEE WHAT " + who +
               " PLANS. TRIM THE WICK TO SEE AGAIN." + anger;
    }
    const Move move = battle_.nextMove(index);
    const bool clear = battle_.sight() == Sight::Clear;
    const std::string amount = std::to_string(move.amount);
    std::string plan = "WHEN YOUR TURN ENDS, " + who;
    switch (move.kind) {
    case MoveKind::Bite:
        plan += clear ? " WILL BITE YOU FOR " + amount + "."
                      : " WILL BITE YOU.";
        break;
    case MoveKind::Swoop:
        plan += clear ? " WILL SWOOP AT YOU FOR " + amount + "."
                      : " WILL SWOOP AT YOU.";
        break;
    case MoveKind::Hunker:
        plan += clear ? " WILL HUNKER DOWN FOR " + amount + " GUARD."
                      : " WILL HUNKER DOWN.";
        break;
    case MoveKind::Grasp:
        plan += clear ? " WILL GRASP YOU FOR " + amount + "."
                      : " WILL GRASP YOU.";
        break;
    case MoveKind::Snuff:
        // Putting the lamp out has no size to hide.
        return plan + " WILL PUT YOUR LAMP OUT, LEAVING YOU IN THE DARK." +
               anger;
    }
    if (!clear) {
        plan += " YOUR LAMP IS TOO DIM TO SEE HOW MUCH.";
    }
    return plan + anger;
}

std::string Game::foesName() const
{
    const std::vector<Enemy>& enemies = battle_.enemies();
    bool same = true;
    for (const Enemy& enemy : enemies) {
        same = same && enemy.kind == enemies.front().kind;
    }
    if (!same) {
        return "THE ENEMIES";
    }
    return called(enemies.front().kind, enemies.size() > 1);
}

std::string Game::enemyTurnWords() const
{
    // One verb for the lot if they all do the same, as bats do.
    std::vector<int> living;
    for (int i = 0; i < static_cast<int>(foes_.size()); ++i) {
        if (battle_.alive(i)) {
            living.push_back(i);
        }
    }
    if (living.empty()) {
        return "";
    }
    const Enemy& first = battle_.enemies()[static_cast<size_t>(living[0])];
    const MoveKind kind = battle_.nextMove(living[0]).kind;
    for (const int i : living) {
        if (battle_.enemies()[static_cast<size_t>(i)].kind != first.kind ||
            battle_.nextMove(i).kind != kind) {
            return "THE ENEMIES MOVE";
        }
    }
    const bool several = living.size() > 1;
    return called(first.kind, several) + " " + moveVerb(kind, several);
}

void Game::drawWorld(Canvas& c) const
{
    // The lamp's Light sets how far and how strongly it lights the cave.
    const float level = lampLevel();
    const float power = lampPower();
    const CaverPose caver = caverPose();
    const SDL_FPoint lamp = lampSpot(caver);
    const SDL_FPoint target = lampTarget();
    const float radius = 220.0f + 50.0f * level + 90.0f * lampFlare_;
    const float strength = (0.06f + 0.05f * level + 0.3f * lampFlare_) * power;

    // The wall, lit by the lamp, then the rocks in front of it.
    drawCaveWall(c, cave_);
    c.setAdditive(true);
    c.glow(lamp.x + 40.0f, lamp.y + 30.0f, radius * 1.3f, radius,
           rgb(255, 172, 96, strength));
    c.glow(target.x + 120.0f, groundY - 110.0f, radius * 0.7f, radius * 0.5f,
           rgb(255, 190, 130, strength * 0.3f));
    c.setAdditive(false);
    drawCaveRocks(c, cave_, lamp, std::min(1.0f, strength * 2.5f));
    c.setAdditive(true);
    c.glow(lamp.x + 80.0f, groundY + 6.0f, radius * 1.1f, 40.0f,
           rgb(255, 170, 90, strength * 0.55f));
    c.setAdditive(false);

    // Shadows on the floor: the caver's, the Crawler's long one, and a
    // smaller one under each bat, fainter the higher it flies.
    c.glow(caver.x, groundY + 2.0f, 62.0f, 10.0f, rgb(0, 0, 0, 0.6f));
    for (int i = 0; i < static_cast<int>(foes_.size()); ++i) {
        const Foe& foe = foes_[static_cast<size_t>(i)];
        const EnemyKind kind = battle_.enemies()[static_cast<size_t>(i)].kind;
        if (kind == EnemyKind::PaleCrawler) {
            const CrawlerPose pose = crawlerPose(i);
            c.glow(foe.home.x - 30.0f - pose.lunge * 80.0f, groundY + 2.0f,
                   210.0f, 16.0f, rgb(0, 0, 0, 0.55f));
        } else if (kind == EnemyKind::Unlit) {
            c.glow(foe.home.x, groundY + 2.0f, 200.0f, 18.0f,
                   rgb(0, 0, 0, 0.7f));
        } else {
            const BatPose pose = batPose(i);
            const float height = std::clamp((groundY - pose.y) / 300.0f, 0.0f,
                                            1.0f);
            c.glow(pose.x, groundY + 2.0f, 50.0f - 20.0f * height, 7.0f,
                   rgb(0, 0, 0, 0.5f - 0.3f * height));
        }
    }

    // A glow on whatever the chosen card is aimed at.
    if (selected_ >= 0 && stage_ == Stage::Player) {
        const int aim = targetAt(selected_, mouse_.x, mouse_.y);
        const float pulse = 0.8f + 0.2f * std::sin(time_ * 6.0f);
        c.setAdditive(true);
        if (aim >= 0) {
            const SDL_FPoint at = enemySpot(aim);
            const SDL_FRect& box = foes_[static_cast<size_t>(aim)].box;
            c.glow(at.x, at.y, box.w * 0.65f, box.h * 0.65f,
                   rgb(255, 150, 80, 0.2f * pulse));
        } else if (aim == caverTarget) {
            c.glow(caver.x, groundY - 90.0f, 110.0f, 130.0f,
                   rgb(120, 170, 255, 0.2f * pulse));
        }
        c.setAdditive(false);
    }

    // The fallen first, lying on the floor, then the living.
    for (const bool living : {false, true}) {
        for (int i = 0; i < static_cast<int>(foes_.size()); ++i) {
            if (battle_.alive(i) == living) {
                drawFoe(c, i);
            }
        }
    }
    drawCaver(c, caver);

    // While the caver has Guard, a pale barrier hangs in front of them.
    const float shield =
        (battle_.caver().guard > 0 ? 0.6f + 0.15f * std::sin(time_ * 3.0f)
                                   : 0.0f) +
        guardPulse_ * 0.5f;
    c.setAdditive(true);
    if (shield > 0.01f) {
        c.glow(caver.x + 64.0f, groundY - 86.0f, 34.0f, 84.0f,
               rgb(80, 140, 255, 0.22f * shield));
        c.arc(caver.x - 6.0f, groundY - 86.0f, 80.0f, -0.85f, 0.85f, 4.0f,
              rgb(120, 180, 255, 0.7f * shield));
        c.arc(caver.x - 6.0f, groundY - 86.0f, 88.0f, -0.7f, 0.7f, 2.0f,
              rgb(170, 210, 255, 0.45f * shield));
    }

    // The headlamp's beam swings to what it lights, and the flame itself
    // shrinks to an ember as the Light runs out.
    const float flame = 0.35f + 0.65f * std::min(level, 6.0f) / 6.0f;
    drawBeam(c, lamp, beamAngle_, 0.12f + 0.02f * level, 380.0f + 60.0f * level,
             rgb(255, 214, 150, std::min(0.9f, strength * 0.9f)));
    c.glow(lamp.x, lamp.y, 30.0f * flame, 30.0f * flame,
           rgb(255, 226, 170, 0.8f * power));
    c.circle(lamp.x, lamp.y, 3.0f * flame,
             rgb(255, 250, 230, std::min(1.0f, power)));

    // Dust shows only where the lamp lights it.
    for (const Mote& m : motes_) {
        const float d = std::hypot(m.x - lamp.x, m.y - lamp.y);
        const float lit = std::max(0.0f, 1.0f - d / (radius * 1.15f));
        const float twinkle = 0.55f + 0.45f * std::sin(time_ * 1.7f + m.phase);
        if (lit > 0.01f) {
            c.circle(m.x, m.y, m.size,
                     rgb(255, 214, 160, lit * lit * twinkle * 0.8f * power));
        }
    }
    for (const Particle& p : particles_) {
        const float fadeOut = 1.0f - p.age / p.life;
        if (p.look == Look::Spark) {
            c.line(p.x, p.y, p.x - p.vx * 0.035f, p.y - p.vy * 0.035f, p.size,
                   fade(p.color, fadeOut));
        } else if (p.look == Look::Glint) {
            c.circle(p.x, p.y, p.size * (1.0f - 0.5f * p.age / p.life),
                     fade(p.color, fadeOut));
        }
    }
    // A bright slash across the enemy just struck.
    if (slashAge_ < 0.25f) {
        const float a = 1.0f - slashAge_ / 0.25f;
        const float turn = slashAge_ * 3.0f;
        c.arc(slashAt_.x + 60.0f, slashAt_.y - 50.0f, 64.0f, 1.7f + turn,
              3.3f + turn, 7.0f * a, rgb(255, 240, 210, a));
    }
    c.setAdditive(false);

    // Dust puffs, the falling drop and its ripple.
    for (const Particle& p : particles_) {
        if (p.look == Look::Dust) {
            const float t = p.age / p.life;
            c.circle(p.x, p.y, p.size * (1.0f + 3.0f * t),
                     fade(p.color, 1.0f - t));
        }
    }
    if (drip_.active) {
        const float r = 1.2f + 1.6f * drip_.grow;
        const float stretch = drip_.vy > 0.0f ? 1.8f : 1.0f;
        c.ellipse(drip_.x, drip_.y + r, r * 0.8f, r * stretch,
                  rgb(210, 224, 240, 0.85f), rgb(130, 150, 176, 0.85f));
    }
    if (drip_.rippleAge < 0.9f) {
        const float t = drip_.rippleAge / 0.9f;
        drawRipple(c, drip_.rippleX, drip_.rippleY, 4.0f + 34.0f * t,
                   rgb(170, 190, 215, 0.45f * (1.0f - t)));
    }

    // A dark frame around the scene, red for a moment when the caver is
    // hurt, and shade under the cards.
    c.band(640.0f, 330.0f, 560.0f, 300.0f, 980.0f, 640.0f,
           rgb(0, 0, 0, 0.0f), rgb(0, 0, 0, 0.75f));
    c.band(640.0f, 330.0f, 980.0f, 640.0f, 1600.0f, 1200.0f,
           rgb(0, 0, 0, 0.75f), rgb(0, 0, 0, 0.75f));
    if (caverHurt_ > 0.01f) {
        c.band(640.0f, 360.0f, 500.0f, 260.0f, 900.0f, 560.0f,
               rgb(170, 10, 10, 0.0f), rgb(170, 10, 10, 0.5f * caverHurt_));
    }
    c.rect(-40.0f, 460.0f, 1360.0f, 300.0f, rgb(0, 0, 0, 0.0f),
           rgb(0, 0, 0, 0.6f));
}

void Game::drawFoe(Canvas& c, int index) const
{
    switch (battle_.enemies()[static_cast<size_t>(index)].kind) {
    case EnemyKind::PaleCrawler:
        drawCrawler(c, crawlerPose(index));
        break;
    case EnemyKind::DripBat:
        drawBat(c, batPose(index));
        break;
    case EnemyKind::Unlit:
        drawUnlit(c, unlitPose(index));
        break;
    }
}

void Game::drawBar(Canvas& c, float cx, float y, float w,
                   const Fighter& fighter, const BarLook& look,
                   const std::string& name, int preview) const
{
    const float x = cx - w * 0.5f;
    const float h = 18.0f;
    const auto most = static_cast<float>(fighter.maxHealth);
    c.softRect(x, y + 3.0f, w, h, 9.0f, 10.0f, rgb(0, 0, 0, 0.6f));
    if (fighter.guard > 0) {
        c.roundRect(x - 4.0f, y - 4.0f, w + 8.0f, h + 8.0f, 12.0f,
                    rgb(150, 196, 255), rgb(70, 110, 180));
    }
    c.roundRect(x - 2.0f, y - 2.0f, w + 4.0f, h + 4.0f, 10.0f, rgb(10, 8, 8),
                rgb(34, 28, 28));
    const float trail = w * look.trail / most;
    const float shown = w * look.shown / most;
    if (trail > 1.0f) {
        c.roundRect(x, y, trail, h, 8.0f, rgb(255, 228, 204),
                    rgb(220, 172, 150));
    }
    if (shown > 1.0f) {
        c.roundRect(x, y, shown, h, 8.0f, rgb(220, 70, 56), rgb(128, 26, 26));
    }
    if (shown > 8.0f) {
        c.roundRect(x + 4.0f, y + 2.0f, shown - 8.0f, 5.0f, 2.5f,
                    rgb(255, 255, 255, 0.22f), rgb(255, 255, 255, 0.0f));
    }
    // The part of the bar the chosen card would take away flickers.
    if (preview > 0) {
        const float from = w * static_cast<float>(fighter.health - preview) /
                           most;
        const float pulse = 0.45f + 0.3f * std::sin(time_ * 10.0f);
        c.roundRect(x + from, y, shown - from, h, 4.0f,
                    rgb(255, 240, 220, pulse), rgb(255, 240, 220, pulse));
    }
    const std::string health = std::to_string(fighter.health) + " / " +
                               std::to_string(fighter.maxHealth);
    c.text(health, cx + 1.0f, y + h * 0.5f + 1.5f, 10.0f, rgb(0, 0, 0, 0.7f),
           Align::Center, 0.16f);
    c.text(health, cx, y + h * 0.5f, 10.0f, rgb(255, 248, 236), Align::Center,
           0.16f);
    c.text(name, cx, y + h + 16.0f, 9.5f, rgb(206, 192, 170, 0.9f),
           Align::Center);
    if (fighter.guard > 0) {
        const float size = 30.0f * (1.0f + 0.35f * look.guardPop);
        drawShield(c, x - 6.0f, y + h * 0.5f, size, rgb(170, 210, 255),
                   rgb(60, 100, 170));
        c.text(std::to_string(fighter.guard), x - 6.0f, y + h * 0.5f - 1.0f,
               12.0f, rgb(255, 255, 255), Align::Center, 0.17f);
    }
}

void Game::drawIntent(Canvas& c, int index) const
{
    const Foe& foe = foes_[static_cast<size_t>(index)];
    const Enemy& enemy = battle_.enemies()[static_cast<size_t>(index)];
    const Move move = battle_.nextMove(index);
    const Sight sight = battle_.sight();
    const float bob = std::sin(time_ * 2.2f + index) * 3.0f;
    c.push();
    c.translate(foe.intent.x, foe.intent.y + bob);
    c.scale(1.0f + 0.35f * foe.pop);
    c.circle(0.0f, 0.0f, 25.0f, rgb(12, 10, 12));

    // In the dark there is only a question mark where the plan was.
    if (sight == Sight::Dark) {
        c.ellipse(0.0f, 0.0f, 22.0f, 22.0f, rgb(44, 40, 48), rgb(20, 18, 24));
        c.text("?", 0.0f, 1.0f, 22.0f, rgb(176, 166, 186), Align::Center,
               0.16f);
        c.text("HIDDEN", 0.0f, 40.0f, 10.0f, rgb(176, 166, 176, 0.8f),
               Align::Center);
        c.pop();
        return;
    }

    // Otherwise the kind of move shows, and in good light how big it is; an
    // angry enemy's plan burns hotter.
    const bool hits = isHit(move.kind);
    const bool snuff = move.kind == MoveKind::Snuff;
    const float rage = enemy.angry ? 1.0f : 0.0f;
    c.setAdditive(true);
    c.glow(0.0f, 0.0f, 56.0f + 10.0f * rage, 56.0f + 10.0f * rage,
           hits    ? rgb(255, 70 - 30 * static_cast<int>(rage), 50,
                         0.35f + 0.15f * rage)
           : snuff ? rgb(140, 90, 255, 0.3f)
                   : rgb(90, 150, 255, 0.35f));
    c.setAdditive(false);
    c.ellipse(0.0f, 0.0f, 22.0f, 22.0f,
              hits    ? rgb(156, 42, 36)
              : snuff ? rgb(44, 32, 60)
                      : rgb(48, 86, 142),
              hits    ? rgb(78, 18, 18)
              : snuff ? rgb(14, 10, 20)
                      : rgb(22, 40, 76));
    switch (move.kind) {
    case MoveKind::Bite:
        drawFangs(c, 0.0f, 2.0f, 24.0f, rgb(244, 236, 218));
        break;
    case MoveKind::Swoop:
    case MoveKind::Grasp:
        drawClaws(c, 0.0f, 0.0f, 24.0f, rgb(244, 236, 218));
        break;
    case MoveKind::Snuff:
        drawSnuffed(c, 0.0f, 0.0f, 26.0f, time_);
        break;
    case MoveKind::Hunker:
        drawShield(c, 0.0f, 0.0f, 26.0f, rgb(176, 214, 255),
                   rgb(70, 110, 180));
        break;
    }
    // Putting the lamp out has no size to show.
    const bool clear = sight == Sight::Clear;
    const Color number = !clear      ? rgb(200, 186, 170)
                         : enemy.angry ? rgb(255, 130, 96)
                                       : rgb(255, 244, 228);
    if (move.kind != MoveKind::Snuff) {
        c.text(clear ? std::to_string(move.amount) : "?", 33.0f, 1.0f, 22.0f,
               number, Align::Left, 0.16f);
    }
    const std::string label =
        std::string(enemy.angry ? "ANGRY " : "") + moveName(move.kind);
    c.text(label, 0.0f, 40.0f, 10.0f,
           enemy.angry ? rgb(255, 140, 110, 0.95f) : rgb(224, 210, 190, 0.9f),
           Align::Center);
    c.pop();
}

void Game::drawHud(Canvas& c) const
{
    // The caver's bar, then each enemy's bar and plan; the bar of the enemy
    // being aimed at shows what the card would take away.
    drawBar(c, caverFeet.x, barY, 200.0f, battle_.caver(), caverBar_, "CAVER",
            0);
    int aim = noTarget;
    if (selected_ >= 0 && stage_ == Stage::Player) {
        aim = targetAt(selected_, mouse_.x, mouse_.y);
    }
    for (int i = 0; i < static_cast<int>(foes_.size()); ++i) {
        const Foe& foe = foes_[static_cast<size_t>(i)];
        const Enemy& enemy = battle_.enemies()[static_cast<size_t>(i)];
        if (foe.death > 0.5f) {
            continue;
        }
        int preview = 0;
        if (aim == i) {
            const int damage = battle_.damageOf(battle_.kindOf(selected_));
            preview = std::clamp(damage - enemy.body.guard, 0,
                                 enemy.body.health);
        }
        drawBar(c, foe.home.x, barY, foe.barWidth, enemy.body, foe.bar,
                rulesFor(enemy.kind).name, preview);
        const bool fighting = stage_ == Stage::Player ||
                              stage_ == Stage::Discarding ||
                              stage_ == Stage::Enemies;
        if (fighting && battle_.alive(i)) {
            drawIntent(c, i);
        }
    }

    drawLamp(c);
    drawTrack(c);

    // The fight, the turn and the keys, top right.
    c.text("FIGHT " + std::to_string(run_.fight()) + " OF " +
               std::to_string(run_.length()) + "    TURN " +
               std::to_string(battle_.turn()),
           1250.0f, 54.0f, 11.0f, rgb(206, 192, 170, 0.85f), Align::Right,
           0.15f);
    const bool muted = sound_ != nullptr && sound_->muted();
    c.text(muted ? "ESC QUIT    R NEW RUN    M SOUND ON"
                 : "ESC QUIT    R NEW RUN    M MUTE",
           1250.0f, 30.0f, 8.0f, rgb(190, 176, 156, 0.6f), Align::Right);

    // Stamina, as a glowing orb.
    const int stamina = battle_.stamina();
    const bool any = stamina > 0 && stage_ == Stage::Player;
    c.setAdditive(true);
    c.glow(staminaSpot.x, staminaSpot.y, 74.0f, 74.0f,
           rgb(255, 170, 60, any ? 0.3f : 0.05f));
    c.setAdditive(false);
    c.circle(staminaSpot.x, staminaSpot.y, 37.0f, rgb(14, 11, 9));
    c.ellipse(staminaSpot.x, staminaSpot.y, 33.0f, 33.0f,
              any ? rgb(255, 206, 110) : rgb(90, 84, 80),
              any ? rgb(196, 104, 30) : rgb(46, 42, 40));
    c.glow(staminaSpot.x - 9.0f, staminaSpot.y - 13.0f, 15.0f, 9.0f,
           rgb(255, 255, 255, 0.45f));
    c.text(std::to_string(stamina) + "/" +
               std::to_string(tuning_.staminaPerTurn),
           staminaSpot.x, staminaSpot.y + 1.0f, 18.0f,
           any ? rgb(54, 28, 6) : rgb(200, 190, 180), Align::Center, 0.16f);
    c.text("STAMINA", staminaSpot.x, staminaSpot.y + 50.0f, 9.0f,
           rgb(206, 192, 170, 0.85f), Align::Center);

    drawPile(c, drawSpot, countAt(Spot::Draw), -1, "DRAW");
    drawPile(c, discardSpot, countAt(Spot::Discard), topDiscard_, "DISCARD");

    // The End Turn button glows when nothing else can be played.
    const SDL_FRect& b = endTurnBox;
    const bool active = stage_ == Stage::Player;
    const bool hover = active && inside(b, mouse_.x, mouse_.y);
    const float glow = endTurnGlow_ * (0.6f + 0.4f * std::sin(time_ * 4.0f));
    if (glow > 0.01f) {
        c.setAdditive(true);
        c.softRect(b.x, b.y, b.w, b.h, 12.0f, 18.0f,
                   rgb(255, 170, 70, 0.55f * glow));
        c.setAdditive(false);
    }
    c.softRect(b.x, b.y + 3.0f, b.w, b.h, 12.0f, 10.0f, rgb(0, 0, 0, 0.5f));
    c.roundRect(b.x, b.y, b.w, b.h, 12.0f, rgb(22, 17, 12), rgb(22, 17, 12));
    const Color top = !active ? rgb(70, 64, 60)
                      : hover ? rgb(240, 180, 92)
                              : rgb(200, 140, 64);
    const Color bottom = !active ? rgb(42, 38, 36)
                         : hover ? rgb(170, 104, 38)
                                 : rgb(130, 80, 30);
    c.roundRect(b.x + 3.0f, b.y + 3.0f, b.w - 6.0f, b.h - 6.0f, 10.0f, top,
                bottom);
    c.text("END TURN", b.x + b.w * 0.5f, b.y + b.h * 0.5f + 1.0f, 14.0f,
           active ? rgb(42, 22, 8) : rgb(150, 140, 130), Align::Center, 0.16f);

    // The hint sits left of center, between the caver's name and the
    // enemies' names.
    const std::string words = hint();
    if (!words.empty()) {
        c.text(words, 530.0f, 503.0f, 10.5f,
               rgb(232, 218, 196, 0.7f + 0.2f * std::sin(time_ * 3.0f)),
               Align::Center);
    }
}

void Game::drawLamp(Canvas& c) const
{
    const int light = battle_.light();
    const Sight sight = battle_.sight();
    const Color words = sight == Sight::Clear ? rgb(255, 214, 150)
                        : sight == Sight::Dim ? rgb(255, 164, 84)
                                              : rgb(255, 110, 90);
    drawFlame(c, lightSpot.x, lightSpot.y + 14.0f, 5.0f + 2.0f * lampLevel(),
              time_);
    c.text("LIGHT " + std::to_string(light), lightSpot.x + 24.0f,
           lightSpot.y, 15.0f, words, Align::Left, 0.15f);

    // A pip for each point of Light, and a mark where the lamp goes dim;
    // the pip that will burn out next turn flickers, and one that has just
    // burned out cools from orange to dark.
    const float left = lightSpot.x + 24.0f;
    const float top = lightSpot.y + 15.0f;
    const bool cooling = burnAge_ < 0.8f;
    const int pips = std::max({light, tuning_.startingLight,
                               tuning_.dimLight + 1,
                               cooling ? burnPip_ + 1 : 0});
    for (int i = 0; i < pips; ++i) {
        const float x = left + i * 13.0f;
        Color upper = rgb(46, 40, 36);
        Color lower = rgb(26, 22, 20);
        if (i < light) {
            const bool next = i == light - 1 && stage_ == Stage::Player;
            const float glow =
                next ? 0.65f + 0.35f * std::sin(time_ * 6.0f) : 1.0f;
            upper = shade(rgb(255, 214, 120), glow);
            lower = shade(rgb(214, 124, 40), glow);
        } else if (i == burnPip_ && cooling) {
            const float t = burnAge_ / 0.8f;
            upper = mix(rgb(255, 120, 60), upper, t);
            lower = mix(rgb(170, 50, 20), lower, t);
        }
        c.roundRect(x - 1.0f, top - 1.0f, 11.0f, 15.0f, 3.5f, rgb(8, 6, 6),
                    rgb(8, 6, 6));
        c.roundRect(x, top, 9.0f, 13.0f, 3.0f, upper, lower);
    }
    const float mark = left + tuning_.dimLight * 13.0f - 2.5f;
    c.line(mark, top - 4.0f, mark, top + 17.0f, 1.2f,
           rgb(220, 170, 110, 0.55f));

    // What the darkness is hiding, said plainly.
    if (sight == Sight::Dim) {
        c.text("TOO DIM TO SEE HOW HARD THEY HIT", left, top + 30.0f, 9.0f,
               words);
    } else if (sight == Sight::Dark) {
        c.text("DARK: THEIR PLANS ARE HIDDEN AND THEY HIT +" +
                   std::to_string(tuning_.darkDamage),
               left, top + 30.0f, 9.0f, words);
    }
}

void Game::drawPile(Canvas& c, SDL_FPoint at, int count, int topCard,
                    const char* label) const
{
    c.push();
    c.translate(at.x, at.y);
    c.scale(pileScale);
    if (count == 0) {
        c.roundRect(-cardWidth * 0.5f, -cardHeight * 0.5f, cardWidth,
                    cardHeight, 13.0f, rgb(255, 255, 255, 0.06f),
                    rgb(255, 255, 255, 0.02f));
    }
    const bool faceUp =
        topCard >= 0 &&
        cards_[static_cast<size_t>(topCard)].spot == Spot::Discard;
    const int layers = std::min(count, 4);
    for (int i = layers - 1; i >= 0; --i) {
        c.push();
        c.translate(i * 5.0f, i * 6.0f);
        if (i == 0 && faceUp) {
            drawCardFace(c, battle_.kindOf(topCard), true, time_);
        } else {
            drawCardBack(c);
        }
        c.pop();
    }
    c.pop();
    if (count > 0) {
        c.circle(at.x + 30.0f, at.y + 40.0f, 14.0f, rgb(12, 10, 12));
        c.ellipse(at.x + 30.0f, at.y + 40.0f, 12.0f, 12.0f, rgb(84, 72, 96),
                  rgb(44, 38, 52));
        c.text(std::to_string(count), at.x + 30.0f, at.y + 40.0f, 11.0f,
               rgb(250, 242, 230), Align::Center, 0.16f);
    }
    c.text(label, at.x, at.y + 60.0f, 9.0f, rgb(206, 192, 170, 0.75f),
           Align::Center);
}

void Game::drawCards(Canvas& c) const
{
    const int focus = selected_ >= 0 ? selected_ : hovered_;
    // The hand, then cards left behind as it empties, then the raised card.
    for (const int id : handOrder_) {
        if (id != focus) {
            drawCard(c, id);
        }
    }
    for (size_t id = 0; id < cards_.size(); ++id) {
        const auto card = static_cast<int>(id);
        if (cards_[id].spot == Spot::Hand && card != focus &&
            std::find(handOrder_.begin(), handOrder_.end(), card) ==
                handOrder_.end()) {
            drawCard(c, card);
        }
    }
    if (focus >= 0 && cards_[static_cast<size_t>(focus)].spot == Spot::Hand) {
        drawCard(c, focus);
    }
    // Cards still flying to a pile, then cards being played, on top.
    for (const Spot spot : {Spot::Draw, Spot::Discard, Spot::Played}) {
        for (size_t id = 0; id < cards_.size(); ++id) {
            const CardSprite& card = cards_[id];
            // A card this close to its pile is drawn as part of the pile.
            const bool landed =
                std::fabs(card.x - card.targetX) < 10.0f &&
                std::fabs(card.y - card.targetY) < 10.0f &&
                std::fabs(card.scale - card.targetScale) < 0.05f;
            if (card.spot == spot && (spot == Spot::Played || !landed)) {
                drawCard(c, static_cast<int>(id));
            }
        }
    }
}

void Game::drawCard(Canvas& c, int card) const
{
    const CardSprite& s = cards_[static_cast<size_t>(card)];
    const CardKind kind = battle_.kindOf(card);
    const float wobble =
        s.wobble > 0.0f ? std::sin(s.wobble * 60.0f) * 20.0f * s.wobble : 0;
    const bool inHand = s.spot == Spot::Hand;
    const bool affordable = !inHand || stage_ != Stage::Player ||
                            rulesFor(kind).cost <= battle_.stamina();
    c.push();
    c.translate(s.x + wobble, s.y);
    c.rotate(s.angle);
    c.scale(s.scale);
    if (card == selected_) {
        c.setAdditive(true);
        c.softRect(-cardWidth * 0.5f, -cardHeight * 0.5f, cardWidth,
                   cardHeight, 14.0f, 24.0f,
                   rgb(255, 180, 80, 0.55f + 0.2f * std::sin(time_ * 5.0f)));
        c.setAdditive(false);
    } else if (inHand && rulesFor(kind).damageInDark > 0 &&
               battle_.sight() == Sight::Dark) {
        // A card that's stronger in the dark glows when the lamp is out.
        c.setAdditive(true);
        c.softRect(-cardWidth * 0.5f, -cardHeight * 0.5f, cardWidth,
                   cardHeight, 14.0f, 22.0f,
                   rgb(150, 110, 255, 0.45f + 0.2f * std::sin(time_ * 4.0f)));
        c.setAdditive(false);
    } else if (card == hovered_ && affordable && stage_ == Stage::Player) {
        c.setAdditive(true);
        c.softRect(-cardWidth * 0.5f, -cardHeight * 0.5f, cardWidth,
                   cardHeight, 14.0f, 16.0f, rgb(255, 240, 220, 0.2f));
        c.setAdditive(false);
    }
    if (s.spot == Spot::Draw) {
        drawCardBack(c);
    } else {
        drawCardFace(c, kind, affordable, time_ + card * 0.7f);
    }
    c.pop();
}

void Game::drawAim(Canvas& c) const
{
    if (selected_ < 0 || stage_ != Stage::Player) {
        return;
    }
    const CardSprite& card = cards_[static_cast<size_t>(selected_)];
    if (card.spot != Spot::Hand) {
        return;
    }
    const SDL_FPoint from{card.x, card.y - cardHeight * 0.5f * card.scale};
    const SDL_FPoint to = mouse_;
    const SDL_FPoint bend{from.x + (to.x - from.x) * 0.3f,
                          std::min(from.y, to.y) - 90.0f};
    const bool ready = targetAt(selected_, to.x, to.y) != noTarget;
    const Color color =
        ready ? rgb(255, 196, 96) : rgb(214, 204, 190, 0.75f);

    // A dotted curve whose dots creep toward the pointer.
    constexpr int dots = 14;
    const float creep = std::fmod(time_ * 1.5f, 1.0f);
    for (int i = 0; i < dots; ++i) {
        const float t = (i + creep) / dots;
        const SDL_FPoint p = curvePoint(from, bend, to, t);
        c.circle(p.x, p.y, 2.0f + 3.5f * t, fade(color, 0.3f + 0.7f * t));
    }
    const SDL_FPoint back = curvePoint(from, bend, to, 0.94f);
    const float angle = std::atan2(to.y - back.y, to.x - back.x);
    const SDL_FPoint d{std::cos(angle), std::sin(angle)};
    const SDL_FPoint side{-d.y, d.x};
    const SDL_FPoint head[3] = {
        {to.x + d.x * 10.0f, to.y + d.y * 10.0f},
        {to.x - d.x * 12.0f + side.x * 11.0f,
         to.y - d.y * 12.0f + side.y * 11.0f},
        {to.x - d.x * 12.0f - side.x * 11.0f,
         to.y - d.y * 12.0f - side.y * 11.0f}};
    c.polygon(head, 3, color);

    // Beside the pointer, what a click there would do.
    const std::string name = rulesFor(battle_.kindOf(selected_)).name;
    const std::string words = ready ? "PLAY " + name : "NOW CLICK AN ENEMY";
    float x = to.x + 20.0f;
    if (x + c.textWidth(words, 10.0f) > 1270.0f) {
        x = to.x - 20.0f - c.textWidth(words, 10.0f);
    }
    c.text(words, x + 1.0f, to.y - 19.0f, 10.0f, rgb(0, 0, 0, 0.7f),
           Align::Left, 0.16f);
    c.text(words, x, to.y - 20.0f, 10.0f,
           ready ? rgb(255, 214, 140) : rgb(236, 226, 210), Align::Left,
           0.16f);
}

void Game::drawWords(Canvas& c) const
{
    for (const Floater& f : floaters_) {
        const float t = f.age / f.life;
        const float pop = 1.0f + 0.6f * (1.0f - smooth(f.age / 0.16f));
        const float alpha = 1.0f - smooth((t - 0.65f) / 0.35f);
        c.push();
        c.translate(f.x, f.y);
        c.scale(pop);
        c.text(f.text, 1.5f, 2.0f, f.size, rgb(0, 0, 0, 0.6f * alpha),
               Align::Center, 0.17f);
        c.text(f.text, 0.0f, 0.0f, f.size, fade(f.color, alpha),
               Align::Center, 0.17f);
        c.pop();
    }

    constexpr float life = 1.5f;
    if (bannerAge_ < life) {
        const float in = smooth(bannerAge_ / 0.18f);
        const float out = 1.0f - smooth((bannerAge_ - (life - 0.35f)) / 0.35f);
        const float a = std::min(in, out);
        const float y = 130.0f;
        c.rect(0.0f, y - 46.0f, 1280.0f, 46.0f, rgb(0, 0, 0, 0.0f),
               rgb(0, 0, 0, 0.55f * a));
        c.rect(0.0f, y, 1280.0f, 46.0f, rgb(0, 0, 0, 0.55f * a),
               rgb(0, 0, 0, 0.0f));
        c.push();
        c.translate(640.0f, y - 4.0f);
        c.scale(1.0f + 0.12f * (1.0f - in));
        c.text(bannerText_, 0.0f, 0.0f, 30.0f, rgb(250, 236, 210, a),
               Align::Center, 0.12f);
        c.pop();
        if (!bannerSub_.empty()) {
            c.text(bannerSub_, 640.0f, y + 26.0f, 11.0f,
                   rgb(214, 194, 164, 0.9f * a), Align::Center);
        }
    }
}

void Game::drawTooltip(Canvas& c) const
{
    const std::string tip = tooltip();
    if (tip.empty()) {
        return;
    }
    const std::vector<std::string> lines = c.wrap(tip, 10.0f, 240.0f);
    float w = 0.0f;
    for (const std::string& line : lines) {
        w = std::max(w, c.textWidth(line, 10.0f));
    }
    w += 24.0f;
    const float h = static_cast<float>(lines.size()) * 17.0f + 14.0f;
    float x = mouse_.x + 18.0f;
    float y = mouse_.y + 18.0f;
    if (x + w > 1270.0f) {
        x = mouse_.x - w - 12.0f;
    }
    if (y + h > 712.0f) {
        y = mouse_.y - h - 10.0f;
    }
    c.softRect(x, y + 3.0f, w, h, 8.0f, 10.0f, rgb(0, 0, 0, 0.55f));
    c.roundRect(x, y, w, h, 8.0f, rgb(48, 43, 50), rgb(28, 25, 30));
    for (size_t i = 0; i < lines.size(); ++i) {
        c.text(lines[i], x + 12.0f, y + 15.0f + static_cast<float>(i) * 17.0f,
               10.0f, rgb(238, 228, 212));
    }
}

void Game::drawOffers(Canvas& c) const
{
    if (stage_ != Stage::Choosing) {
        return;
    }
    const float t = smooth(stageTime_ / 0.5f);
    const bool several = battle_.enemies().size() > 1;
    c.rect(0.0f, 0.0f, 1280.0f, 720.0f, rgb(0, 0, 0, 0.65f * t),
           rgb(0, 0, 0, 0.65f * t));
    c.text(foesName() + (several ? " FALL" : " FALLS"), 640.0f, 150.0f, 34.0f,
           rgb(255, 214, 140, t), Align::Center, 0.12f);
    c.text("FIGHT " + std::to_string(run_.fight()) + " OF " +
               std::to_string(run_.length()) +
               " WON. CHOOSE A CARD FOR YOUR DECK.",
           640.0f, 196.0f, 13.0f, rgb(226, 212, 190, t), Align::Center);

    // Each card rises from below; the one picked flies into the deck while
    // the others fall away.
    const float leave =
        picked_ >= 0 ? smooth((stageTime_ - pickedAt_) / 0.6f) : 0.0f;
    const int hover = offerAt(mouse_.x, mouse_.y);
    for (int i = 0; i < static_cast<int>(offers_.size()); ++i) {
        const SDL_FPoint at = offerSpot(i);
        const float rise = smooth((stageTime_ - 0.1f * i) / 0.45f);
        float x = at.x;
        float y = at.y + (1.0f - rise) * 300.0f;
        float scale = offerScale;
        if (i == picked_) {
            x += (drawSpot.x - x) * leave;
            y += (drawSpot.y - y) * leave;
            scale += (pileScale - scale) * leave;
        } else if (picked_ >= 0) {
            y += leave * 500.0f;
        } else if (i == hover) {
            y -= 16.0f;
            scale *= 1.06f;
        }
        c.push();
        c.translate(x, y);
        c.scale(scale);
        if (i == hover && picked_ < 0) {
            c.setAdditive(true);
            c.softRect(-cardWidth * 0.5f, -cardHeight * 0.5f, cardWidth,
                       cardHeight, 14.0f, 24.0f,
                       rgb(255, 190, 90, 0.5f + 0.2f * std::sin(time_ * 5.0f)));
            c.setAdditive(false);
        }
        drawCardFace(c, offers_[static_cast<size_t>(i)], true,
                     time_ + i * 0.9f);
        c.pop();
    }

    const Fighter& caver = battle_.caver();
    c.text("YOUR HEALTH, " + std::to_string(caver.health) + " OF " +
               std::to_string(caver.maxHealth) +
               ", CARRIES INTO THE NEXT FIGHT. CLICK A CARD OR PRESS 1, 2 "
               "OR 3.",
           640.0f, 580.0f, 10.0f, rgb(206, 192, 170, 0.85f * t),
           Align::Center);
}

void Game::drawTrack(Canvas& c) const
{
    // A stop for each fight on a path sloping down the cave: fights won are
    // dim and ticked, the current one glows, and the boss's is the biggest.
    const int count = run_.length();
    const float left = 640.0f - static_cast<float>(count - 1) * 30.0f;
    SDL_FPoint stops[8];
    for (int i = 0; i < count && i < 8; ++i) {
        stops[i] = {left + static_cast<float>(i) * 60.0f,
                    24.0f + static_cast<float>(i) * 5.0f};
    }
    for (int i = 0; i + 1 < count && i + 1 < 8; ++i) {
        c.line(stops[i].x, stops[i].y, stops[i + 1].x, stops[i + 1].y, 2.0f,
               rgb(150, 126, 100, 0.45f));
    }
    for (int i = 0; i < count && i < 8; ++i) {
        const SDL_FPoint at = stops[i];
        const std::vector<EnemyKind>& enemies = run_.enemiesOf(i + 1);
        const bool boss = enemies.front() == EnemyKind::Unlit;
        const bool won = i < run_.wins();
        const bool current = !won && i == run_.fight() - 1;
        const float r = boss ? 16.0f : 12.0f;
        if (current) {
            c.setAdditive(true);
            c.glow(at.x, at.y, r * 2.6f, r * 2.6f,
                   rgb(255, 170, 70, 0.3f + 0.1f * std::sin(time_ * 3.0f)));
            c.setAdditive(false);
        }
        c.circle(at.x, at.y, r + 2.5f, rgb(10, 8, 8));
        c.ellipse(at.x, at.y, r, r,
                  current ? rgb(250, 196, 104)
                  : won   ? rgb(70, 62, 56)
                          : rgb(46, 40, 48),
                  current ? rgb(190, 110, 34)
                  : won   ? rgb(40, 36, 32)
                          : rgb(22, 20, 26));
        const Color mark = current ? rgb(60, 30, 10)
                           : won   ? rgb(150, 140, 128)
                                   : rgb(196, 186, 176);
        if (boss) {
            // The boss's stop shows its empty face and cold eyes.
            c.circle(at.x, at.y, r * 0.62f, rgb(4, 4, 8));
            c.circle(at.x - 3.5f, at.y - 1.0f, 1.6f, rgb(200, 224, 255));
            c.circle(at.x + 3.5f, at.y - 1.0f, 1.6f, rgb(200, 224, 255));
        } else if (enemies.front() == EnemyKind::PaleCrawler) {
            drawFangs(c, at.x, at.y + 1.0f, 13.0f, mark);
        } else {
            drawClaws(c, at.x, at.y, 13.0f, mark);
        }
        if (won) {
            c.line(at.x - 5.0f, at.y + 1.0f, at.x - 1.0f, at.y + 5.0f, 2.4f,
                   rgb(140, 214, 130));
            c.line(at.x - 1.0f, at.y + 5.0f, at.x + 7.0f, at.y - 5.0f, 2.4f,
                   rgb(140, 214, 130));
        }
    }
}

void Game::drawRunEnd(Canvas& c) const
{
    const bool won = stage_ == Stage::Victory;
    if (stage_ != Stage::Lost && !won) {
        return;
    }
    const float t = smooth((stageTime_ - (won ? 0.1f : 1.3f)) / 0.6f);
    if (t <= 0.0f) {
        return;
    }
    const bool several = battle_.enemies().size() > 1;
    const FightStats& stats = battle_.stats();
    const Fighter& caver = battle_.caver();
    c.rect(0.0f, 0.0f, 1280.0f, 720.0f, rgb(0, 0, 0, 0.65f * t),
           rgb(0, 0, 0, 0.65f * t));
    const float y = 214.0f + (1.0f - t) * 24.0f;
    const std::string length = std::to_string(run_.length());
    if (won) {
        c.text(foesName() + " FALLS", 640.0f, y, 36.0f,
               rgb(255, 214, 140, t), Align::Center, 0.12f);
        c.text("YOU MADE IT DOWN THROUGH ALL " + length + " FIGHTS", 640.0f,
               y + 44.0f, 13.0f, rgb(226, 212, 190, t), Align::Center);
    } else {
        c.text(foesName() + (several ? " WIN" : " WINS"), 640.0f, y, 36.0f,
               rgb(255, 122, 100, t), Align::Center, 0.12f);
        c.text("YOUR RUN ENDS IN FIGHT " + std::to_string(run_.fight()) +
                   " OF " + length,
               640.0f, y + 44.0f, 13.0f, rgb(226, 212, 190, t),
               Align::Center);
    }

    constexpr int rowCount = 5;
    const std::string rows[2][rowCount][2] = {
        {{"FIGHTS WON", std::to_string(run_.wins())},
         {"CARDS IN YOUR DECK", std::to_string(run_.deck().size())},
         {"LIGHT LEFT", std::to_string(battle_.light())},
         {"DAMAGE DEALT THIS FIGHT", std::to_string(stats.damageDealt)},
         {"CARDS PLAYED THIS FIGHT", std::to_string(stats.cardsPlayed)}},
        {{"HEALTH LEFT", std::to_string(caver.health) + " / " +
                             std::to_string(caver.maxHealth)},
         {"CARDS IN YOUR DECK", std::to_string(run_.deck().size())},
         {"TURNS TAKEN", std::to_string(run_.turns())},
         {"LIGHT LEFT", std::to_string(battle_.light())},
         {"CARDS PLAYED IN THE LAST FIGHT",
          std::to_string(stats.cardsPlayed)}},
    };
    for (int i = 0; i < rowCount; ++i) {
        const float rowY = y + 90.0f + static_cast<float>(i) * 24.0f;
        const std::string* row = rows[won ? 1 : 0][i];
        c.text(row[0], 490.0f, rowY, 11.0f, rgb(200, 186, 166, t));
        c.text(row[1], 790.0f, rowY, 11.0f, rgb(255, 246, 232, t),
               Align::Right, 0.15f);
    }

    const SDL_FRect& b = againBox;
    const bool hover = inside(b, mouse_.x, mouse_.y);
    c.softRect(b.x, b.y + 3.0f, b.w, b.h, 12.0f, 10.0f,
               rgb(0, 0, 0, 0.5f * t));
    c.roundRect(b.x, b.y, b.w, b.h, 12.0f, rgb(22, 17, 12, t),
                rgb(22, 17, 12, t));
    c.roundRect(b.x + 3.0f, b.y + 3.0f, b.w - 6.0f, b.h - 6.0f, 10.0f,
                hover ? rgb(240, 180, 92, t) : rgb(200, 140, 64, t),
                hover ? rgb(170, 104, 38, t) : rgb(130, 80, 30, t));
    c.text(won ? "PLAY AGAIN" : "TRY AGAIN", b.x + b.w * 0.5f,
           b.y + b.h * 0.5f + 1.0f, 14.0f, rgb(42, 22, 8, t), Align::Center,
           0.16f);
    c.text("OR PRESS R", 640.0f, b.y + b.h + 18.0f, 9.0f,
           rgb(200, 186, 166, 0.8f * t), Align::Center);
}
