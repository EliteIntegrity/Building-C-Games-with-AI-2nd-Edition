#include "battle.h"

#include <algorithm>

namespace {

// The printed rules of every kind of card, in CardKind order: name, text,
// cost, damage, damage in the dark, Guard, Light and cards drawn.
const CardRules cardRules[] = {
    {"Pick Swing", "Deal 5 damage.", 1, 5, 0, 0, 0, 0},
    {"Brace", "Gain 4 Guard.", 1, 0, 0, 4, 0, 0},
    {"Trim the Wick", "+1 Light.\nDraw a card.", 0, 0, 0, 0, 1, 1},
    {"Heavy Hammer", "Deal 11 damage.", 2, 11, 0, 0, 0, 0},
    {"Rope Line", "Gain 3 Guard.\nDraw a card.", 1, 0, 0, 3, 0, 1},
    {"Lamp Oil", "+3 Light.", 1, 0, 0, 0, 3, 0},
    {"Blind Swing", "Deal 5 damage,\n12 in the dark.", 1, 5, 12, 0, 0, 0},
};

// What every kind of enemy is like, in EnemyKind order: name, health, the
// moves it repeats, and how much harder it hits once angered.
const EnemyRules enemyRules[] = {
    {"Pale Crawler", 24,
     {{MoveKind::Bite, 6}, {MoveKind::Bite, 6}, {MoveKind::Hunker, 8}}, 0},
    {"Drip Bat", 10, {{MoveKind::Swoop, 3}}, 2},
    {"The Unlit", 80,
     {{MoveKind::Grasp, 10}, {MoveKind::Grasp, 14}, {MoveKind::Snuff, 0}},
     0},
};

} // namespace

const CardRules& rulesFor(CardKind kind)
{
    return cardRules[static_cast<int>(kind)];
}

bool isAttack(CardKind kind)
{
    return rulesFor(kind).damage > 0;
}

bool isHit(MoveKind kind)
{
    return kind == MoveKind::Bite || kind == MoveKind::Swoop ||
           kind == MoveKind::Grasp;
}

const EnemyRules& rulesFor(EnemyKind kind)
{
    return enemyRules[static_cast<int>(kind)];
}

Battle::Battle(unsigned seed, const std::vector<CardKind>& deck,
               const std::vector<EnemyKind>& enemies, int caverHealth,
               const Tuning& tuning)
    : tuning_(tuning),
      rng_(seed),
      deck_(deck),
      caver_{caverHealth, tuning.caverHealth, 0},
      light_(tuning.startingLight)
{
    for (const EnemyKind kind : enemies) {
        const int health = rulesFor(kind).health;
        enemies_.push_back({kind, {health, health, 0}, 0, false});
    }
    for (int card = 0; card < deckSize(); ++card) {
        drawPile_.push_back(card);
    }
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);
    startTurn();
}

bool Battle::canPlay(int handIndex) const
{
    if (phase_ != Phase::PlayerTurn || handIndex < 0 ||
        handIndex >= static_cast<int>(hand_.size())) {
        return false;
    }
    return rulesFor(deck_[hand_[handIndex]]).cost <= stamina_;
}

Hit Battle::play(int handIndex, int target)
{
    Hit hit;
    if (!canPlay(handIndex)) {
        return hit;
    }
    const int card = hand_[handIndex];
    const CardRules& rules = rulesFor(deck_[card]);
    const int damage = damageOf(deck_[card]);
    if (damage > 0 && !alive(target)) {
        return hit;
    }
    hand_.erase(hand_.begin() + handIndex);
    moves_.push_back({card, Pile::Hand, Pile::Discard, true});
    stamina_ -= rules.cost;
    ++stats_.cardsPlayed;

    if (damage > 0) {
        hit = strike(enemies_[target].body, damage);
        stats_.damageDealt += hit.lost;
        if (!alive(target)) {
            angerAllies(target);
        }
    }
    caver_.guard += rules.guard;
    light_ += rules.light;
    draw(rules.draw);

    // The card reaches the discard pile only after it has done its work, so
    // a shuffle that its own draw causes leaves it out.
    discard_.push_back(card);
    bool anyAlive = false;
    for (int i = 0; i < static_cast<int>(enemies_.size()); ++i) {
        anyAlive = anyAlive || alive(i);
    }
    if (!anyAlive) {
        phase_ = Phase::Won;
    }
    return hit;
}

void Battle::endTurn()
{
    if (phase_ != Phase::PlayerTurn) {
        return;
    }
    for (const int card : hand_) {
        discard_.push_back(card);
        moves_.push_back({card, Pile::Hand, Pile::Discard, false});
    }
    hand_.clear();
    phase_ = Phase::EnemyTurn;
}

Hit Battle::enemyMove(int index)
{
    Hit hit;
    if (phase_ != Phase::EnemyTurn || !alive(index)) {
        return hit;
    }
    Enemy& enemy = enemies_[index];
    // An enemy's Guard lasts until its own next turn, which is now.
    enemy.body.guard = 0;
    const Move move = nextMove(index);
    ++enemy.moveIndex;
    if (isHit(move.kind)) {
        // In the dark, enemies hit harder.
        const bool dark = sight() == Sight::Dark;
        hit = strike(caver_, move.amount + (dark ? tuning_.darkDamage : 0));
        hit.dark = dark;
        stats_.damageTaken += hit.lost;
        stats_.damageSoaked += hit.soaked;
        if (caver_.health == 0) {
            phase_ = Phase::Lost;
        }
    } else if (move.kind == MoveKind::Snuff) {
        light_ = 0;
    } else {
        enemy.body.guard += move.amount;
    }
    return hit;
}

void Battle::startTurn()
{
    if (phase_ == Phase::Won || phase_ == Phase::Lost) {
        return;
    }
    // The fight starts with a full lamp, which burns down from turn 2 on.
    if (turn_ > 0) {
        light_ = std::max(0, light_ - tuning_.lightBurn);
    }
    ++turn_;
    caver_.guard = 0;
    stamina_ = tuning_.staminaPerTurn;
    phase_ = Phase::PlayerTurn;
    draw(tuning_.cardsPerTurn);
}

std::vector<CardMove> Battle::takeMoves()
{
    std::vector<CardMove> moves;
    moves.swap(moves_);
    return moves;
}

bool Battle::alive(int enemy) const
{
    return enemy >= 0 && enemy < static_cast<int>(enemies_.size()) &&
           enemies_[enemy].body.health > 0;
}

Move Battle::nextMove(int index) const
{
    const Enemy& enemy = enemies_[index];
    const EnemyRules& rules = rulesFor(enemy.kind);
    const int count = static_cast<int>(rules.moves.size());
    Move move = rules.moves[enemy.moveIndex % count];
    if (enemy.angry && isHit(move.kind)) {
        move.amount += rules.angerDamage;
    }
    return move;
}

int Battle::damageOf(CardKind kind) const
{
    const CardRules& rules = rulesFor(kind);
    if (rules.damageInDark > 0 && sight() == Sight::Dark) {
        return rules.damageInDark;
    }
    return rules.damage;
}

Sight Battle::sight() const
{
    if (light_ <= 0) {
        return Sight::Dark;
    }
    return light_ <= tuning_.dimLight ? Sight::Dim : Sight::Clear;
}

void Battle::draw(int count)
{
    for (int i = 0; i < count; ++i) {
        if (drawPile_.empty()) {
            if (discard_.empty()) {
                return;
            }
            for (const int card : discard_) {
                moves_.push_back({card, Pile::Discard, Pile::Draw, false});
            }
            drawPile_.swap(discard_);
            std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);
        }
        const int card = drawPile_.back();
        drawPile_.pop_back();
        hand_.push_back(card);
        moves_.push_back({card, Pile::Draw, Pile::Hand, false});
    }
}

Hit Battle::strike(Fighter& target, int damage)
{
    Hit hit;
    hit.soaked = std::min(target.guard, damage);
    target.guard -= hit.soaked;
    hit.lost = std::min(target.health, damage - hit.soaked);
    target.health -= hit.lost;
    return hit;
}

void Battle::angerAllies(int fallen)
{
    for (int i = 0; i < static_cast<int>(enemies_.size()); ++i) {
        if (i != fallen && alive(i) &&
            rulesFor(enemies_[i].kind).angerDamage > 0) {
            enemies_[i].angry = true;
        }
    }
}
