#include "DebugFight.h"
#include <cstddef>   // std::size_t, for places in the hand and the fight
#include <iterator>  // std::size, for how many foes there are
#include <utility>   // std::move, to keep the catalog and the tuning
#include <vector>    // std::vector, for the enemies a foe's fight is against
#include "DebugDraw.h"
#include "platform/Saves.h"
#include "rules/Card.h"
#include "rules/Record.h"
#include "rules/View.h"

namespace game
{

namespace
{

// How many fights the choice offers
constexpr std::size_t FOE_COUNT = std::size(rules::FOES);

}

DebugFight::DebugFight(rules::Catalog catalog, content::Tuning tuning)
    : catalog_(std::move(catalog)), tuning_(std::move(tuning))
{
}

const char* DebugFight::title() const
{
    return "Wickdown";
}

bool DebugFight::handle(const SDL_Event& event)
{
    switch (event.type)
    {
    case SDL_EVENT_KEY_DOWN:
        if (event.key.key == SDLK_ESCAPE)
        {
            return false;
        }
        break;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event.button.button == SDL_BUTTON_LEFT)
        {
            pressed_ = spotAt(event.button.x, event.button.y);
        }
        break;

    case SDL_EVENT_MOUSE_BUTTON_UP:
        // A click counts if it begins and ends on the same spot
        if (event.button.button == SDL_BUTTON_LEFT)
        {
            const Spot pressed = pressed_;
            pressed_ = Spot{};
            const Spot released = spotAt(event.button.x, event.button.y);
            if (released == pressed)
            {
                click(released);
            }
        }
        break;

    default:
        break;
    }
    return true;
}

void DebugFight::draw(SDL_Renderer* renderer)
{
    if (fight_.has_value())
    {
        drawFight(renderer);
    }
    else
    {
        drawChoice(renderer);
    }
}

DebugFight::Spot DebugFight::spotAt(float x, float y) const
{
    if (!fight_.has_value())
    {
        for (std::size_t place = 0; place < FOE_COUNT; ++place)
        {
            if (isIn(x, y, choiceArea(place, FOE_COUNT)))
            {
                return Spot{Spot::Kind::Foe, static_cast<int>(place)};
            }
        }
        return Spot{};
    }

    if (isIn(x, y, BUTTON_AREA))
    {
        return Spot{Spot::Kind::Button};
    }

    const rules::FightView view = fight_->view();
    for (std::size_t place = 0; place < view.enemies.size(); ++place)
    {
        if (isIn(x, y, enemyArea(place, view.enemies.size())))
        {
            return Spot{Spot::Kind::Enemy, static_cast<int>(place)};
        }
    }
    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        const int at = static_cast<int>(place);
        if (isIn(x, y, cardArea(place, at == picked_)))
        {
            return Spot{Spot::Kind::Card, at};
        }
    }
    return Spot{};
}

void DebugFight::click(const Spot& spot)
{
    switch (spot.kind)
    {
    case Spot::Kind::Foe:
        startFight(rules::FOES[static_cast<std::size_t>(spot.place)]);
        break;

    case Spot::Kind::Card:
        clickCard(spot.place);
        break;

    case Spot::Kind::Enemy:
        // The picked-up card is played at the enemy, if it can be. If not,
        // it stays picked up
        if (picked_ != NO_CARD &&
            choose(rules::Choice::play(picked_, spot.place)))
        {
            picked_ = NO_CARD;
        }
        break;

    case Spot::Kind::Button:
        // Once the fight is over, the button goes back to the choice
        if (fight_->view().over)
        {
            fight_.reset();
            note_.clear();
        }
        else
        {
            choose(rules::Choice::endTurn());
        }
        picked_ = NO_CARD;
        break;

    case Spot::Kind::Nothing:
        // A click on nothing puts the picked-up card back
        picked_ = NO_CARD;
        break;
    }
}

void DebugFight::clickCard(int place)
{
    // A click on the picked-up card puts it back
    if (place == picked_)
    {
        picked_ = NO_CARD;
        return;
    }

    picked_ = NO_CARD;
    const rules::FightView view = fight_->view();
    const rules::Card& card = view.hand[static_cast<std::size_t>(place)];
    const rules::CardDef* def = catalog_.findCard(card.id);
    if (def == nullptr)
    {
        return;
    }
    if (!rules::needsTarget(*def))
    {
        choose(rules::Choice::play(place, rules::NO_TARGET));
    }
    else if (playable(place))
    {
        picked_ = place;
    }
}

bool DebugFight::playable(int place) const
{
    if (fight_->canApply(rules::Choice::play(place, rules::NO_TARGET)))
    {
        return true;
    }
    const int enemies = static_cast<int>(fight_->view().enemies.size());
    for (int target = 0; target < enemies; ++target)
    {
        if (fight_->canApply(rules::Choice::play(place, target)))
        {
            return true;
        }
    }
    return false;
}

bool DebugFight::choose(const rules::Choice& choice)
{
    if (!fight_->apply(choice))
    {
        return false;
    }
    if (fight_->view().over)
    {
        saveRecord();
    }
    return true;
}

void DebugFight::saveRecord()
{
    rules::Record record;
    record.seed = fight_->seed();
    record.choices = fight_->choices();

    // A record doesn't say whom its fight was against, so its file's name
    // does, for the runner to be told
    const std::string name = rules::foeName(foe_) + "-" +
                             std::to_string(record.seed) + ".txt";
    const std::string problem = platform::saveText(name, record.toText());

    // Either way, the note names the file, and so the seed, which nothing
    // shows while the fight is on
    const std::string file = std::string(platform::SAVES_FOLDER) + "/" + name;
    if (problem.empty())
    {
        note_ = "The fight's record is saved as " + file;
    }
    else
    {
        note_ = "Couldn't save the fight's record as " + file + ". " +
                problem;
        SDL_Log("Couldn't save the fight's record: %s", problem.c_str());
    }
}

void DebugFight::startFight(rules::Foe foe)
{
    std::uint32_t seed = SDL_rand_bits();
    while (seed == lastSeed_)
    {
        seed = SDL_rand_bits();
    }
    lastSeed_ = seed;
    foe_ = foe;
    fight_.emplace(catalog_,
                   rules::starterFight(foe, tuning_.startingDeck,
                                       tuning_.startingHealth, seed));
    picked_ = NO_CARD;
    note_.clear();
}

std::string DebugFight::foeLabel(rules::Foe foe) const
{
    // Each kind of enemy, in the order they stand, by its name, with how
    // many there are when there's more than one. An s makes each name so
    // far a plural
    std::vector<std::string> ids;
    std::vector<int> counts;
    for (const std::string& id : rules::foeEnemies(foe))
    {
        if (!ids.empty() && ids.back() == id)
        {
            ++counts.back();
            continue;
        }
        ids.push_back(id);
        counts.push_back(1);
    }

    std::string label;
    for (std::size_t kind = 0; kind < ids.size(); ++kind)
    {
        const rules::EnemyDef* def = catalog_.findEnemy(ids[kind]);
        const std::string name = def != nullptr ? def->name : ids[kind];
        label += kind == 0 ? "" : " and ";
        label += counts[kind] == 1
                     ? name
                     : std::to_string(counts[kind]) + " " + name + "s";
    }
    return label;
}

void DebugFight::drawChoice(SDL_Renderer* renderer)
{
    drawTitle(renderer, "Choose a fight");
    for (std::size_t place = 0; place < FOE_COUNT; ++place)
    {
        const bool pressed =
            pressed_ == Spot{Spot::Kind::Foe, static_cast<int>(place)};
        drawButton(renderer, choiceArea(place, FOE_COUNT),
                   foeLabel(rules::FOES[place]), true, pressed);
    }
}

void DebugFight::drawFight(SDL_Renderer* renderer)
{
    const rules::FightView view = fight_->view();
    drawHeading(renderer, view);
    drawHero(renderer, view);
    for (std::size_t place = 0; place < view.enemies.size(); ++place)
    {
        const bool target =
            picked_ != NO_CARD &&
            fight_->canApply(
                rules::Choice::play(picked_, static_cast<int>(place)));
        drawEnemy(renderer, enemyArea(place, view.enemies.size()),
                  view.enemies[place], view.visibility, catalog_, target);
    }
    drawEvents(renderer, fight_->events(), view, catalog_);
    drawNote(renderer, note_);

    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        const int at = static_cast<int>(place);
        const bool lifted =
            at == picked_ || pressed_ == Spot{Spot::Kind::Card, at};
        drawCard(renderer, cardArea(place, at == picked_), view.hand[place],
                 catalog_, playable(at), lifted);
    }

    const bool pressed = pressed_ == Spot{Spot::Kind::Button};
    if (view.over)
    {
        drawButton(renderer, BUTTON_AREA, "New Fight", true, pressed);
    }
    else
    {
        drawButton(renderer, BUTTON_AREA, "End Turn",
                   fight_->canApply(rules::Choice::endTurn()), pressed);
    }
}

}
