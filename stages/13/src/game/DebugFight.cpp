#include "DebugFight.h"
#include <cstddef>   // std::size_t, for places in the hand and the fight
#include <utility>   // std::move, to keep the catalog and the tuning
#include <vector>    // std::vector, for the enemies in the row
#include "DebugDraw.h"
#include "FightDraw.h"
#include "platform/Saves.h"
#include "rules/Card.h"
#include "rules/Record.h"
#include "rules/SavedFight.h"
#include "rules/View.h"

namespace game
{

DebugFight::DebugFight(rules::Catalog catalog, content::Tuning tuning)
    : catalog_(std::move(catalog)), tuning_(std::move(tuning)),
      choice_(catalog_, tuning_.startingDeck)
{
}

const char* DebugFight::title() const
{
    return "Wickdown";
}

bool DebugFight::handle(const SDL_Event& event)
{
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)
    {
        return false;
    }

    // Before a fight, the choice has every press and click
    if (!fight_.has_value())
    {
        const std::optional<rules::FightStart> start = choice_.handle(event);
        if (start.has_value())
        {
            startFight(*start);
        }
        return true;
    }

    switch (event.type)
    {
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
        choice_.draw(renderer);
    }
}

DebugFight::Spot DebugFight::spotAt(float x, float y) const
{
    if (isIn(x, y, BUTTON_AREA))
    {
        return Spot{Spot::Kind::Button};
    }

    const rules::FightView view = fight_->view();
    const std::vector<std::size_t> shown = enemiesShown(view);
    for (std::size_t box = 0; box < shown.size(); ++box)
    {
        if (isIn(x, y, enemyArea(box, shown.size())))
        {
            return Spot{Spot::Kind::Enemy, static_cast<int>(shown[box])};
        }
    }
    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        const int at = static_cast<int>(place);
        if (isIn(x, y, cardArea(place, view.hand.size(), at == picked_)))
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
        saveFight();
    }
    return true;
}

void DebugFight::saveFight()
{
    // The save says how the fight began, so the runner can begin it the
    // same way, and its file's name says whom it was against and its seed
    rules::SavedFight saved;
    saved.start = start_;
    saved.record.seed = fight_->seed();
    saved.record.choices = fight_->choices();
    const std::string name =
        rules::recordFileName(start_.foe, saved.record.seed);
    const std::string problem = platform::saveText(name, saved.toText());

    // Either way, the note names the file, and so the seed, which nothing
    // shows while the fight is on
    const std::string file = std::string(platform::SAVES_FOLDER) + "/" + name;
    if (problem.empty())
    {
        note_ = "The fight is saved as " + file;
    }
    else
    {
        note_ = "Couldn't save the fight as " + file + ". " + problem;
        SDL_Log("Couldn't save the fight: %s", problem.c_str());
    }
}

void DebugFight::startFight(const rules::FightStart& start)
{
    std::uint32_t seed = SDL_rand_bits();
    while (seed == lastSeed_)
    {
        seed = SDL_rand_bits();
    }
    lastSeed_ = seed;
    start_ = start;
    fight_.emplace(catalog_,
                   rules::starterFight(start, catalog_, tuning_.startingDeck,
                                       tuning_.startingHealth, seed));
    picked_ = NO_CARD;
    pressed_ = Spot{};
    note_.clear();

    // A fight can be over as it starts, as when a find's FightStart wins it
    if (fight_->view().over)
    {
        saveFight();
    }
}

void DebugFight::drawFight(SDL_Renderer* renderer)
{
    const rules::FightView view = fight_->view();
    drawHeading(renderer, view);
    drawHero(renderer, view, catalog_);

    // The row may leave out the dead, so each box knows its enemy's place,
    // and the events say which enemies have just arrived
    const std::vector<std::size_t> shown = enemiesShown(view);
    const std::vector<bool> arrived =
        newArrivals(fight_->events(), view.enemies.size());
    for (std::size_t box = 0; box < shown.size(); ++box)
    {
        const std::size_t place = shown[box];
        const bool target =
            picked_ != NO_CARD &&
            fight_->canApply(
                rules::Choice::play(picked_, static_cast<int>(place)));
        drawEnemy(renderer, enemyArea(box, shown.size()), view, place,
                  catalog_, target, arrived[place]);
    }
    drawEvents(renderer, fight_->events(), view, catalog_);
    drawNote(renderer, note_);

    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        const int at = static_cast<int>(place);
        const bool lifted =
            at == picked_ || pressed_ == Spot{Spot::Kind::Card, at};
        drawCard(renderer, cardArea(place, view.hand.size(), at == picked_),
                 view.hand[place], catalog_, playable(at), lifted);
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
