#include "run.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace {

// How many of each card the caver starts a run with.
const std::pair<CardKind, int> startingDeck[] = {
    {CardKind::PickSwing, 4},
    {CardKind::Brace, 4},
    {CardKind::TrimTheWick, 2},
};

// The cards a won fight can offer.
const CardKind rewardCards[] = {
    CardKind::HeavyHammer,
    CardKind::RopeLine,
    CardKind::LampOil,
    CardKind::BlindSwing,
};

// How many cards a won fight offers to choose from.
constexpr int cardsOffered = 3;

// The fights before the boss, which each run shuffles into a new order.
const std::vector<EnemyKind> earlyFights[] = {
    {EnemyKind::PaleCrawler},
    {EnemyKind::PaleCrawler},
    {EnemyKind::DripBat, EnemyKind::DripBat},
    {EnemyKind::DripBat, EnemyKind::DripBat},
};

// The last fight of every run.
const std::vector<EnemyKind> bossFight = {EnemyKind::Unlit};

} // namespace

Run::Run(unsigned seed, const Tuning& tuning)
    : tuning_(tuning),
      rng_(seed),
      fights_(std::begin(earlyFights), std::end(earlyFights)),
      health_(tuning.caverHealth)
{
    std::shuffle(fights_.begin(), fights_.end(), rng_);
    fights_.push_back(bossFight);
    for (const auto& [kind, count] : startingDeck) {
        for (int i = 0; i < count; ++i) {
            deck_.push_back(kind);
        }
    }
}

Battle Run::startFight()
{
    fight_ = std::min(fight_ + 1, length());
    return Battle(static_cast<unsigned>(rng_()), deck_, enemies(), health_,
                  tuning_);
}

void Run::endFight(const Battle& battle)
{
    health_ = battle.caver().health;
    turns_ += battle.turn();
    if (battle.phase() == Phase::Won) {
        ++wins_;
    }
}

std::vector<CardKind> Run::offerCards()
{
    std::vector<CardKind> cards(std::begin(rewardCards),
                                std::end(rewardCards));
    std::shuffle(cards.begin(), cards.end(), rng_);
    cards.resize(cardsOffered);
    return cards;
}

void Run::addCard(CardKind kind)
{
    deck_.push_back(kind);
}

const std::vector<EnemyKind>& Run::enemies() const
{
    return enemiesOf(fight_);
}

const std::vector<EnemyKind>& Run::enemiesOf(int fight) const
{
    const int index = std::clamp(fight, 1, length()) - 1;
    return fights_[static_cast<size_t>(index)];
}
