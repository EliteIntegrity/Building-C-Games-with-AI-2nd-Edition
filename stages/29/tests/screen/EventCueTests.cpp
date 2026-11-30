// Our own tests of eventCue(), from Chapter 20: the one function every
// screen asks which cue an event plays, held to what src/sound/Cues.h says
// beside each cue, in the words of the events
#include <optional>   // std::optional and std::nullopt, for the cues
#include <set>        // std::set, for the cues that events play
#include <string>     // std::string, for ids
#include <utility>    // std::pair and std::move, for kinds and parts
#include <vector>     // std::vector, for parts and events
#include "doctest/doctest.h"
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "screen/EventCue.h"
#include "sound/Cues.h"

using namespace rules;
using screen::CueFacts;
using screen::eventCue;
using sound::Cue;

namespace
{

// A catalog with a card of each kind, the swing, the brace and the hook,
// and the crawler, whose moves are an Attack, a Guard move and a Trick, in
// that order
Catalog cueCatalog()
{
    Catalog catalog;
    for (const auto& [id, kind] :
         {std::pair{"swing", CardKind::Attack},
          std::pair{"brace", CardKind::Skill},
          std::pair{"hook", CardKind::Gear}})
    {
        CardDef card;
        card.id = id;
        card.kind = kind;
        catalog.cards[card.id] = card;
    }
    EnemyDef enemy;
    enemy.id = "crawler";
    for (const auto& [id, kind] :
         {std::pair{"bite", MoveKind::Attack},
          std::pair{"curl", MoveKind::Guard},
          std::pair{"hiss", MoveKind::Trick}})
    {
        MoveDef move;
        move.id = id;
        move.kind = kind;
        enemy.moves.push_back(move);
    }
    catalog.enemies[enemy.id] = enemy;
    return catalog;
}

// An event of this kind, about this one, with this amount
Event eventOf(EventKind kind, int who = HERO, int amount = 0)
{
    Event event;
    event.kind = kind;
    event.who = who;
    event.amount = amount;
    return event;
}

// A card event, for a card with this id
Event cardEvent(EventKind kind, const std::string& id)
{
    Event event = eventOf(kind);
    event.card = Card{id, 0};
    return event;
}

// A hit on this one that cost this much health, its Guard stopping this
// much, with these parts
Event hit(int who, int amount, int blocked, std::vector<Part> parts)
{
    Event event = eventOf(EventKind::Damaged, who, amount);
    event.blocked = blocked;
    event.parts = std::move(parts);
    return event;
}

// A part of a hit, of this kind and amount
Part part(PartKind kind, int amount, Status status = Status::Might)
{
    Part made;
    made.kind = kind;
    made.amount = amount;
    made.status = status;
    return made;
}

// The cue of an event, with a catalog of a card of each kind and the
// crawler at place 0
std::optional<Cue> cueOf(const Event& event, int light = 5)
{
    static const Catalog catalog = cueCatalog();
    return eventCue(event, catalog, CueFacts{{"crawler"}, light});
}

}

TEST_CASE("A fight's cards play their cues, and a Gear card's play none")
{
    CHECK(cueOf(cardEvent(EventKind::Drew, "swing")) == Cue::CardsDraw);
    CHECK(cueOf(eventOf(EventKind::Shuffled, HERO, 7)) == Cue::CardsShuffle);
    CHECK(cueOf(eventOf(EventKind::DrawPileRefilled, HERO, 7)) ==
          std::nullopt);
    CHECK(cueOf(cardEvent(EventKind::Played, "swing")) ==
          Cue::CardsPlayAttack);
    CHECK(cueOf(cardEvent(EventKind::Played, "brace")) ==
          Cue::CardsPlaySkill);
    CHECK(cueOf(cardEvent(EventKind::Played, "hook")) == std::nullopt);
    CHECK(cueOf(cardEvent(EventKind::PutInPlay, "hook")) == Cue::CardsGear);
    CHECK(cueOf(cardEvent(EventKind::Discarded, "brace")) ==
          Cue::CardsDiscard);
    CHECK(cueOf(cardEvent(EventKind::UsedUp, "brace")) == Cue::CardsUsedUp);
    CHECK(cueOf(cardEvent(EventKind::CardAdded, "brace")) == Cue::CardsAdded);

    // A card the catalog doesn't have plays nothing as it's played
    CHECK(cueOf(cardEvent(EventKind::Played, "nothing")) == std::nullopt);
}

TEST_CASE("A hit plays by whom it lands on, what it cost and how heavy it is")
{
    const int enemy = 0;

    // A Pick Swing's 5 on an enemy, and the Heavy Hammer's 11, or 10 made
    // of its parts, even with some of it stopped by Guard
    CHECK(cueOf(hit(enemy, 5, 0, {part(PartKind::Base, 5)})) ==
          Cue::CombatHit);
    CHECK(cueOf(hit(enemy, 9, 0,
                    {part(PartKind::Base, 9),
                     part(PartKind::Status, 0, Status::Might)})) ==
          Cue::CombatHit);
    CHECK(cueOf(hit(enemy, 8, 3, {part(PartKind::Base, 11)})) ==
          Cue::CombatHitHeavy);
    CHECK(cueOf(hit(enemy, 10, 0,
                    {part(PartKind::Base, 8),
                     part(PartKind::Status, 2, Status::Might)})) ==
          Cue::CombatHitHeavy);

    // A hit that cost an enemy no health, however heavy, is blocked
    CHECK(cueOf(hit(enemy, 0, 5, {part(PartKind::Base, 5)})) ==
          Cue::CombatHitBlocked);
    CHECK(cueOf(hit(enemy, 0, 12, {part(PartKind::Base, 12)})) ==
          Cue::CombatHitBlocked);
    CHECK(cueOf(hit(enemy, 0, 0, {part(PartKind::Base, 0)})) ==
          Cue::CombatHitBlocked);

    // A hit on the hero hurts, or the hero's Guard holds
    CHECK(cueOf(hit(HERO, 4, 2, {part(PartKind::Base, 6)})) ==
          Cue::CombatHurt);
    CHECK(cueOf(hit(HERO, 12, 0, {part(PartKind::Base, 12)})) ==
          Cue::CombatHurt);
    CHECK(cueOf(hit(HERO, 0, 6, {part(PartKind::Base, 6)})) ==
          Cue::CombatBlocked);

    // A Bleed's damage, with no Base part, ticks for anyone, in place of a
    // hit's cue
    const std::vector<Part> bleed = {part(PartKind::Status, 3, Status::Bleed)};
    CHECK(cueOf(hit(enemy, 3, 0, bleed)) == Cue::StatusBleedTick);
    CHECK(cueOf(hit(HERO, 3, 0, bleed)) == Cue::StatusBleedTick);
}

TEST_CASE("The hero's Guard plays as it's gained and lost, and an enemy's "
          "doesn't")
{
    CHECK(cueOf(eventOf(EventKind::GuardGained, HERO, 5)) == Cue::CombatGuard);
    CHECK(cueOf(eventOf(EventKind::GuardGained, 0, 5)) == std::nullopt);
    CHECK(cueOf(eventOf(EventKind::GuardLost, HERO, 5)) ==
          Cue::CombatGuardLost);
    CHECK(cueOf(eventOf(EventKind::GuardLost, 0, 5)) == std::nullopt);
    CHECK(cueOf(eventOf(EventKind::Healed, HERO, 4)) == Cue::CombatHeal);
    CHECK(cueOf(eventOf(EventKind::Healed, 0, 4)) == Cue::CombatHeal);
}

TEST_CASE("Turns, and a fight's end, play theirs, and its numbers don't")
{
    CHECK(cueOf(eventOf(EventKind::TurnStarted, HERO, 2)) == Cue::CombatTurn);
    CHECK(cueOf(eventOf(EventKind::TurnEnded)) == Cue::CombatEnemiesTurn);
    CHECK(cueOf(eventOf(EventKind::FightWon)) == Cue::CombatWon);
    CHECK(cueOf(eventOf(EventKind::FightLost)) == Cue::CombatLost);
    CHECK(cueOf(eventOf(EventKind::FightStarted)) == std::nullopt);
    CHECK(cueOf(eventOf(EventKind::StaminaChanged, HERO, -1)) ==
          std::nullopt);
    CHECK(cueOf(eventOf(EventKind::HealthSet, HERO, 20)) == std::nullopt);
}

TEST_CASE("A status plays only as it's gained, for anyone")
{
    const std::pair<Status, Cue> statuses[] = {
        {Status::Might, Cue::StatusMight},
        {Status::Footing, Cue::StatusFooting},
        {Status::Bleed, Cue::StatusBleed},
        {Status::Shaken, Cue::StatusShaken},
        {Status::Exposed, Cue::StatusExposed}};
    for (const auto& [status, cue] : statuses)
    {
        CAPTURE(static_cast<int>(status));
        for (const int who : {HERO, 0})
        {
            Event gained = eventOf(EventKind::StatusChanged, who, 2);
            gained.status = status;
            CHECK(cueOf(gained) == cue);
            Event fell = gained;
            fell.amount = -1;
            CHECK(cueOf(fell) == std::nullopt);
        }
    }
}

TEST_CASE("An enemy's move plays the cue of its kind, from the catalog")
{
    CHECK(cueOf(eventOf(EventKind::EnemyMoved, 0, 0)) == Cue::EnemiesAttack);
    CHECK(cueOf(eventOf(EventKind::EnemyMoved, 0, 1)) == Cue::EnemiesGuard);
    CHECK(cueOf(eventOf(EventKind::EnemyMoved, 0, 2)) == Cue::EnemiesTrick);

    // An enemy or a move the facts and the catalog don't have plays nothing
    CHECK(cueOf(eventOf(EventKind::EnemyMoved, 1, 0)) == std::nullopt);
    CHECK(cueOf(eventOf(EventKind::EnemyMoved, 0, 3)) == std::nullopt);

    CHECK(cueOf(eventOf(EventKind::Arrived, 1, 6)) == Cue::EnemiesArrive);
    CHECK(cueOf(eventOf(EventKind::Died, 0)) == Cue::EnemiesDie);
    CHECK(cueOf(eventOf(EventKind::FindWoke, HERO, 0)) == Cue::FindsWake);
    CHECK(cueOf(eventOf(EventKind::FindBroke, HERO, 0)) == Cue::FindsBreak);
}

TEST_CASE("The lamp plays as its Light rises and falls, and goes out at 0")
{
    CHECK(cueOf(eventOf(EventKind::LightChanged, HERO, 2), 7) == Cue::LampUp);
    CHECK(cueOf(eventOf(EventKind::LightChanged, HERO, -1), 3) ==
          Cue::LampDown);
    CHECK(cueOf(eventOf(EventKind::LightChanged, HERO, -1), 1) ==
          Cue::LampDown);
    CHECK(cueOf(eventOf(EventKind::LightChanged, HERO, -1), 0) ==
          Cue::LampOut);
    CHECK(cueOf(eventOf(EventKind::LightChanged, HERO, -3), 0) ==
          Cue::LampOut);
}

TEST_CASE("The run's own events play by which way they change things")
{
    // A run's own events need no facts
    static const Catalog catalog = cueCatalog();
    const auto runCue = [](EventKind kind, int amount)
    { return eventCue(eventOf(kind, HERO, amount), catalog); };
    CHECK(runCue(EventKind::Moved, 2) == Cue::RunStep);
    CHECK(runCue(EventKind::SilverChanged, 15) == Cue::RunCoinsIn);
    CHECK(runCue(EventKind::SilverChanged, -45) == Cue::RunCoinsOut);
    CHECK(runCue(EventKind::CardGained, 0) == Cue::RunCardGained);
    CHECK(runCue(EventKind::CardLeftBehind, 3) == Cue::RunCardRemoved);
    CHECK(runCue(EventKind::CardMended, 4) == Cue::RunMend);
    CHECK(runCue(EventKind::FindGained, 0) == Cue::RunFind);
    CHECK(runCue(EventKind::LampChanged, 1) == Cue::RunTrim);
    CHECK(runCue(EventKind::LampChanged, -1) == Cue::LampDown);
    CHECK(runCue(EventKind::HealthChanged, 15) == Cue::RunRest);
    CHECK(runCue(EventKind::HealthChanged, -6) == Cue::RunHurt);
    CHECK(runCue(EventKind::RunWon, 0) == Cue::RunWon);
    CHECK(runCue(EventKind::RunLost, 0) == Cue::RunLost);
    CHECK(runCue(EventKind::RunStarted, 0) == std::nullopt);
    CHECK(runCue(EventKind::CardsOffered, 3) == std::nullopt);
    CHECK(runCue(EventKind::Discovered, 0) == std::nullopt);
}

TEST_CASE("Every cue but the screens' own, the flicker and the loops is some "
          "event's, and no event plays those")
{
    // Every kind of event, about the hero and about an enemy, with amounts
    // up and down, at a Light of 0 and above, and a hit of each kind
    std::set<Cue> played;
    const auto hear = [&played](const Event& event, int light)
    {
        const std::optional<Cue> cue = cueOf(event, light);
        if (cue.has_value())
        {
            played.insert(*cue);
        }
    };
    for (int kind = 0; kind <= static_cast<int>(EventKind::RunLost); ++kind)
    {
        for (const int who : {HERO, 0})
        {
            for (const int amount : {-1, 0, 1, 2})
            {
                for (const int light : {0, 3})
                {
                    Event event = eventOf(static_cast<EventKind>(kind), who,
                                          amount);
                    for (const char* card : {"swing", "brace", "hook"})
                    {
                        event.card = Card{card, 0};
                        hear(event, light);
                    }
                }
            }
        }
    }
    for (const Status status : STATUSES)
    {
        Event gained = eventOf(EventKind::StatusChanged, HERO, 1);
        gained.status = status;
        hear(gained, 5);
    }
    hear(hit(0, 11, 0, {part(PartKind::Base, 11)}), 5);
    hear(hit(0, 5, 0, {part(PartKind::Base, 5)}), 5);
    hear(hit(0, 0, 5, {part(PartKind::Base, 5)}), 5);
    hear(hit(HERO, 5, 0, {part(PartKind::Base, 5)}), 5);
    hear(hit(HERO, 0, 5, {part(PartKind::Base, 5)}), 5);

    std::set<Cue> expected;
    for (const sound::CueFile& cue : sound::CUES)
    {
        const bool screens = cue.name.substr(0, 3) == "ui.";
        if (!screens && !cue.loops && cue.cue != Cue::LampFlicker)
        {
            expected.insert(cue.cue);
        }
    }
    CHECK(played == expected);
}
