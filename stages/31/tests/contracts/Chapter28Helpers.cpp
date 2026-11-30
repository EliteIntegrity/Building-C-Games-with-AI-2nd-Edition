// The helpers for Chapter 28's tests, as Chapter28Helpers.h gives them.
#include "Chapter28Helpers.h"
#include <cstddef>      // std::size_t, for places in lists
#include "bot/Bot.h"
#include "content/Load.h"
#include "rules/Run.h"
#include "doctest/doctest.h"
#include "Chapter25Helpers.h"
#include "Chapter26Helpers.h"
#include "Chapter27Helpers.h"
#include "DataHelpers.h"
#include "TestHelpers.h"

using namespace rules;

rules::Fight fightAgainst(const std::vector<std::string>& enemies,
                          const std::vector<std::string>& deck,
                          const std::vector<std::string>& finds, int light)
{
    FightSetup setup = setupWith(deck, enemies);
    setup.finds = finds;
    setup.light = light;
    return Fight(realData().catalog, setup);
}

std::vector<Event> made(Fight& fight, const Choice& choice)
{
    const std::size_t before = fight.events().size();
    REQUIRE(fight.apply(choice));
    const std::vector<Event>& all = fight.events();
    return std::vector<Event>(
        all.begin() + static_cast<std::ptrdiff_t>(before), all.end());
}

std::vector<Event> lightChanges(const std::vector<Event>& events)
{
    std::vector<Event> found;
    for (const Event& event : events)
    {
        if (event.kind == EventKind::LightChanged)
        {
            found.push_back(event);
        }
    }
    return found;
}

EnemyView met(const std::string& id, const Intention& intention)
{
    const EnemyDef* def = realData().catalog.findEnemy(id);
    REQUIRE(def != nullptr);
    EnemyView enemy;
    enemy.id = id;
    enemy.health = def->health;
    enemy.maxHealth = def->health;
    enemy.intention = intention;
    return enemy;
}

Intention named(const std::string& move, MoveKind kind, int amount)
{
    Intention intention{kind, amount};
    intention.move = move;
    return intention;
}

Intention unnamed(MoveKind kind)
{
    Intention intention;
    intention.kind = kind;
    intention.acts = true;
    return intention;
}

FightView viewOf(const std::vector<EnemyView>& enemies)
{
    FightView view;
    view.health = 50;
    view.maxHealth = 50;
    view.stamina = 3;
    view.light = 6;
    view.visibility = Visibility::Bright;
    view.turn = 1;
    view.enemies = enemies;
    return view;
}

Event moved(int place, int move)
{
    return Event{EventKind::EnemyMoved, place, move};
}

std::string drawnText(const screen::draw::RecordingCanvas& canvas)
{
    std::string text;
    for (const std::string& piece : canvas.texts())
    {
        text += (text.empty() ? "" : " ") + piece;
    }
    return text;
}

RunSetup runSetup(std::uint32_t seed)
{
    const content::Content& data = realData();
    return newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
                  data.tuning.startingHealth, seed, data.fingerprint);
}

Reached playedTo(Stop moment)
{
    const content::Content& data = realData();
    for (std::uint32_t seed = 1; seed <= 40; ++seed)
    {
        Run run(data.catalog, runSetup(seed));
        for (int step = 0; step < 5000; ++step)
        {
            const RunPhase phase = run.state().phase;
            if (phase == RunPhase::Won || phase == RunPhase::Lost)
            {
                break;
            }
            const std::vector<Choice> legal = run.allowed();
            REQUIRE(!legal.empty());
            const Choice choice =
                phase == RunPhase::Fight
                    ? bot::chooseInFight(run.fight()->view(), legal,
                                         data.catalog)
                    : bot::chooseInRun(run.view(), legal, data.catalog);
            const std::size_t before = run.events().size();
            REQUIRE(run.apply(choice));
            const bool fighting = run.state().phase == RunPhase::Fight &&
                                  run.fight() != nullptr &&
                                  !run.fight()->view().over;
            const bool reached =
                moment == Stop::TurnEnded
                    ? fighting && choice == Choice::endTurn()
                    : run.state().phase == RunPhase::Camp;
            if (reached)
            {
                Reached at;
                at.seed = seed;
                at.choices = run.choices();
                at.record = run.record().toText();
                at.view = run.view();
                if (fighting)
                {
                    at.fight = run.fight()->view();
                }
                const std::vector<Event>& all = run.events();
                at.events = std::vector<Event>(
                    all.begin() + static_cast<std::ptrdiff_t>(before),
                    all.end());
                return at;
            }
        }
    }
    FAIL("No run from seeds 1 to 40 reached the moment");
    return {};
}

std::string shown(const std::string& record, const std::string& name)
{
    const std::string folder = freshFolder("chapter28-" + name);
    writeFile(folder, "record.txt", record);
    const Checked checked =
        runRunner("show " + quotedWord(folder + "/record.txt"),
                  folder + "/said.txt");
    REQUIRE(checked.code == 0);
    return checked.said;
}

Catalog chapter28Catalog()
{
    Catalog catalog = chapter26Catalog();
    const auto add = [&catalog](const std::string& id, CardKind kind,
                                int cost, std::vector<Effect> effects)
    {
        CardDef card;
        card.id = id;
        card.name = id;
        card.kind = kind;
        card.cost = cost;
        card.effects = effects;
        catalog.cards[id] = card;
        return &catalog.cards[id];
    };
    const auto effect = [](EffectKind kind, int amount)
    {
        Effect made;
        made.kind = kind;
        made.amount = amount;
        made.target = kind == EffectKind::Damage ? Target::Chosen
                                                 : Target::Self;
        return made;
    };
    add("peek", CardKind::Skill, 0, {effect(EffectKind::Draw, 1)});
    add("scout", CardKind::Skill, 1, {effect(EffectKind::Draw, 2)});
    add("oil", CardKind::Skill, 1, {effect(EffectKind::ChangeLight, 3)});
    add("douse", CardKind::Skill, 0,
        {effect(EffectKind::SetLight, 0), effect(EffectKind::GainStamina, 2)});
    add("lights", CardKind::Skill, 1, {effect(EffectKind::SetLight, 0)});
    add("dim_peek", CardKind::Skill, 0,
        {effect(EffectKind::ChangeLight, -1), effect(EffectKind::Draw, 1)});
    CardDef* trumpet = add("trumpet", CardKind::Gear, 1, {});
    trumpet->perks = {Perk{PerkKind::SeeIntentionsInDim, 0}};
    const auto mendable = [&](const std::string& id, Rarity rarity, int cost,
                              int damage)
    {
        CardDef* card =
            add(id, CardKind::Attack, cost,
                {effect(EffectKind::Damage, damage)});
        card->rarity = rarity;
        card->mended = id + "_plus";
        CardDef* plus = add(id + "_plus", CardKind::Attack, cost,
                            {effect(EffectKind::Damage, damage + 3)});
        plus->rarity = Rarity::Mended;
    };
    mendable("pick", Rarity::Starter, 1, 5);
    mendable("rare_blow", Rarity::Rare, 2, 9);
    mendable("dear_blow", Rarity::Common, 2, 7);
    return catalog;
}
