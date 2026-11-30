#include "DebugFight.h"
#include <cstddef>   // std::size_t, for places in the hand and the fight
#include <cstdint>   // std::uint32_t, for a new fight's seed
#include <utility>   // std::move, to keep the catalog
#include "DebugDraw.h"
#include "platform/Saves.h"
#include "rules/Card.h"
#include "rules/Record.h"
#include "rules/View.h"

namespace game
{

DebugFight::DebugFight(rules::Catalog catalog,
                       const rules::FightSetup& setup)
    : catalog_(std::move(catalog)), setup_(setup), fight_(catalog_, setup_)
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
    const rules::FightView view = fight_.view();
    drawHeading(renderer, view);
    drawHero(renderer, view);
    for (std::size_t place = 0; place < view.enemies.size(); ++place)
    {
        const bool target =
            picked_ != NO_CARD &&
            fight_.canApply(
                rules::Choice::play(picked_, static_cast<int>(place)));
        drawEnemy(renderer, enemyArea(place, view.enemies.size()),
                  view.enemies[place], view.visibility, catalog_, target);
    }
    drawEvents(renderer, fight_.events(), view, catalog_);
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
        drawButton(renderer, "New Fight", true, pressed);
    }
    else
    {
        drawButton(renderer, "End Turn",
                   fight_.canApply(rules::Choice::endTurn()), pressed);
    }
}

DebugFight::Spot DebugFight::spotAt(float x, float y) const
{
    if (isIn(x, y, BUTTON_AREA))
    {
        return Spot{Spot::Kind::Button};
    }

    const rules::FightView view = fight_.view();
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
        if (fight_.view().over)
        {
            newFight();
        }
        else
        {
            choose(rules::Choice::endTurn());
            picked_ = NO_CARD;
        }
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
    const rules::FightView view = fight_.view();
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
    if (fight_.canApply(rules::Choice::play(place, rules::NO_TARGET)))
    {
        return true;
    }
    const int enemies = static_cast<int>(fight_.view().enemies.size());
    for (int target = 0; target < enemies; ++target)
    {
        if (fight_.canApply(rules::Choice::play(place, target)))
        {
            return true;
        }
    }
    return false;
}

bool DebugFight::choose(const rules::Choice& choice)
{
    if (!fight_.apply(choice))
    {
        return false;
    }
    if (fight_.view().over)
    {
        saveRecord();
    }
    return true;
}

void DebugFight::saveRecord()
{
    rules::Record record;
    record.seed = fight_.seed();
    record.choices = fight_.choices();

    const std::string name = std::to_string(record.seed) + ".txt";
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

void DebugFight::newFight()
{
    std::uint32_t seed = SDL_rand_bits();
    while (seed == setup_.seed)
    {
        seed = SDL_rand_bits();
    }
    setup_.seed = seed;
    fight_ = rules::Fight(catalog_, setup_);
    picked_ = NO_CARD;
    note_.clear();
}

}
