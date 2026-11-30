// The steps of a run's choices, from Chapter 16: going down the map, the
// run's fights and what their ends bring, and the choices at each place.
#include "RunSteps.h"
#include <cstddef>   // std::size_t, for places in lists
#include <utility>   // std::move, for the run's fight
#include "Amounts.h"

// From Chapter 16, the steps of a run's choices, as Run.h says: going down
// the map, the run's fights and what their ends bring, and the choices at
// each kind of place. What each outcome does is in RunOutcomes.cpp
namespace rules
{

RunSteps::RunSteps(const Catalog& catalog, const RunSetup& setup,
                   RunState& state, std::vector<Event>& events,
                   std::optional<Fight>& fight)
    : catalog_(catalog), setup_(setup), state_(state), events_(events),
      fight_(fight)
{
}

void RunSteps::make(const Choice& choice)
{
    switch (state_.phase)
    {
    case RunPhase::Map:
        path(choice.target);
        break;
    case RunPhase::Fight:
        fightChoice(choice);
        break;
    case RunPhase::Reward:
        rewardChoice(choice);
        break;
    case RunPhase::Camp:
        campChoice(choice);
        break;
    case RunPhase::Trader:
        traderChoice(choice);
        break;
    case RunPhase::Discovery:
        optionChoice(choice);
        break;
    case RunPhase::Won:
    case RunPhase::Lost:
        break;
    }
}

void RunSteps::path(int column)
{
    add(EventKind::Moved, column);
    state_.level += 1;
    state_.column = column;
    const Place* place = state_.map.placeAt(state_.level, column);
    if (place == nullptr)
    {
        return;
    }
    const std::uint32_t seed = placeSeed(state_.seed, place->level, column);
    enterPlace();
    switch (place->kind)
    {
    case PlaceKind::Fight:
    case PlaceKind::HardFight:
    case PlaceKind::Boss:
        startFight(*place);
        break;
    case PlaceKind::Camp:
        state_.phase = RunPhase::Camp;
        break;
    case PlaceKind::Trader:
    {
        Rng stream = rewardsStreamOf(state_.seed, place->level, column);
        layOut(stream);
        state_.phase = RunPhase::Trader;
        break;
    }
    case PlaceKind::Cache:
    {
        // A find, or once the hero has every one, silver instead
        Rng stream = rewardsStreamOf(state_.seed, place->level, column);
        const std::size_t held = state_.finds.size();
        carryOut(Outcome{OutcomeKind::GainFind}, stream, NO_CARD);
        if (state_.finds.size() == held)
        {
            carryOut(Outcome{OutcomeKind::GainSilver, CACHE_SILVER}, stream,
                     NO_CARD);
        }
        break;
    }
    case PlaceKind::Discovery:
        state_.stream = Rng(streamSeed(seed, Stream::Discoveries));
        discover();
        break;
    }
}

void RunSteps::enterPlace()
{
    // Each find wakes as it would at a fight's moment, in the hero's
    // finds' order, with FindWoke just before the first of its trigger's
    // effects whose condition holds, at the lamp's level, as the Light each
    // fight starts at. Outside a fight, only a Heal at the hero has anyone
    // to land on, and it heals as the Heal outcome does. The rest do nothing
    Rng none{0};
    for (std::size_t place = 0; place < state_.finds.size(); ++place)
    {
        const FindDef* def = catalog_.findFind(state_.finds[place].id);
        if (state_.finds[place].broken || def == nullptr)
        {
            continue;
        }
        for (const Trigger& trigger : def->triggers)
        {
            if (trigger.moment != Moment::PlaceEntered)
            {
                continue;
            }
            bool woke = false;
            for (const Effect& effect : trigger.effects)
            {
                if (!conditionHolds(effect, state_.lamp))
                {
                    continue;
                }
                if (!woke)
                {
                    add(EventKind::FindWoke, static_cast<int>(place));
                    woke = true;
                }
                const bool heals =
                    effect.kind == EffectKind::Heal &&
                    (effect.target == Target::Self ||
                     effect.target == Target::Hero);
                for (int time = 0; heals && time < effect.times; ++time)
                {
                    carryOut(Outcome{OutcomeKind::Heal, effect.amount}, none,
                             NO_CARD);
                }
            }
        }
    }
}

void RunSteps::startFight(const Place& place)
{
    FightSetup fight;
    const EncounterDef* encounter = catalog_.findEncounter(place.encounter);
    if (encounter != nullptr)
    {
        fight.enemies = encounter->enemies;
    }
    fight.deck = state_.deck;
    fight.health = state_.health;
    fight.maxHealth = state_.maxHealth;
    fight.light = state_.lamp;
    fight.seed = placeSeed(state_.seed, place.level, place.column);
    fight.shuffleDeck = setup_.shuffleDeck;
    fight.finds = unbrokenFinds(state_.finds);
    fight.supplies = state_.pack;
    fight.takeBacks = false;
    fight_.emplace(catalog_, fight);
    state_.phase = RunPhase::Fight;
    followFight(0);
}

void RunSteps::fightChoice(const Choice& choice)
{
    const std::size_t from = fight_->events().size();
    fight_->apply(choice);
    followFight(from);
}

void RunSteps::followFight(std::size_t from)
{
    const std::vector<Event>& made = fight_->events();
    for (std::size_t event = from; event < made.size(); ++event)
    {
        events_.push_back(made[event]);
    }
    if (fight_->state().over)
    {
        endFight();
    }
}

void RunSteps::endFight()
{
    // The hero's health is the fight's, and a find that broke there is
    // broken in the run. The fight had the run's unbroken finds, in order
    const FightState& fight = fight_->state();
    state_.health = fight.health;
    state_.pack = unplayed(state_.pack, fight.supplies, fight_->events());
    const std::vector<std::size_t> places = unbrokenPlaces(state_.finds);
    for (std::size_t find = 0;
         find < fight.finds.size() && find < places.size(); ++find)
    {
        if (fight.finds[find].broken)
        {
            state_.finds[places[find]].broken = true;
        }
    }
    if (!fight.won)
    {
        lose();
        return;
    }
    const Place* place = state_.map.placeAt(state_.level, state_.column);
    const PlaceKind kind = place != nullptr ? place->kind : PlaceKind::Fight;
    if (kind == PlaceKind::Boss)
    {
        add(EventKind::RunWon, 0);
        state_.phase = RunPhase::Won;
        return;
    }

    // The rewards: silver, a find after a hard fight, and an offer
    const RunTuning& tuning = setup_.tuning;
    const bool hard = kind == PlaceKind::HardFight;
    Rng stream = rewardsStreamOf(state_.seed, state_.level, state_.column);
    carryOut(Outcome{OutcomeKind::GainSilver,
                     hard ? tuning.hardFightSilver : tuning.fightSilver},
             stream, NO_CARD);
    if (hard)
    {
        carryOut(Outcome{OutcomeKind::GainFind}, stream, NO_CARD);
    }
    carryOut(Outcome{OutcomeKind::PickCard, tuning.rewardCards}, stream,
             NO_CARD);
    state_.phase = state_.offer.empty() ? RunPhase::Map : RunPhase::Reward;
}

void RunSteps::discover()
{
    // Those not come upon yet, in the catalog's order, or once every one
    // has been, all of them
    std::vector<std::string> ids;
    std::vector<std::string> all;
    for (const auto& [id, discovery] : catalog_.discoveries)
    {
        all.push_back(id);
        bool met = false;
        for (const std::string& one : state_.discoveries)
        {
            met = met || one == id;
        }
        if (!met)
        {
            ids.push_back(id);
        }
    }
    if (ids.empty())
    {
        ids = std::move(all);
    }
    if (ids.empty())
    {
        state_.stream = Rng{0};
        return;
    }
    const int last = static_cast<int>(ids.size()) - 1;
    const std::string id =
        ids[static_cast<std::size_t>(state_.stream.range(0, last))];
    state_.discovery = id;
    state_.discoveries.push_back(id);
    add(EventKind::Discovered, 0, id);
    state_.phase = RunPhase::Discovery;
}

void RunSteps::campChoice(const Choice& choice)
{
    const RunTuning& tuning = setup_.tuning;
    Rng none{0};
    if (choice.kind == ChoiceKind::Rest)
    {
        carryOut(Outcome{OutcomeKind::Heal, tuning.restHeal}, none, NO_CARD);
    }
    else if (choice.kind == ChoiceKind::Mend)
    {
        carryOut(Outcome{OutcomeKind::MendCard}, none, choice.card);
    }
    else
    {
        carryOut(Outcome{OutcomeKind::TrimLamp, tuning.trim}, none, NO_CARD);
    }
    state_.phase = RunPhase::Map;
}

void RunSteps::traderChoice(const Choice& choice)
{
    Rng none{0};
    Stock& stock = state_.stock;
    const auto place = static_cast<std::size_t>(choice.card);
    switch (choice.kind)
    {
    case ChoiceKind::BuyCard:
    {
        Ware& ware = stock.cards[place];
        carryOut(Outcome{OutcomeKind::PaySilver, ware.price}, none, NO_CARD);
        carryOut(Outcome{OutcomeKind::AddCard, 0, ware.id}, none, NO_CARD);
        ware.sold = true;
        break;
    }
    case ChoiceKind::BuyFind:
    {
        Ware& ware = stock.finds[place];
        carryOut(Outcome{OutcomeKind::PaySilver, ware.price}, none, NO_CARD);
        carryOut(Outcome{OutcomeKind::GainFind, 0, "", ware.id}, none,
                 NO_CARD);
        ware.sold = true;
        break;
    }
    case ChoiceKind::LeaveCard:
        carryOut(Outcome{OutcomeKind::PaySilver, stock.leavePrice}, none,
                 NO_CARD);
        carryOut(Outcome{OutcomeKind::LeaveCard}, none, choice.card);
        stock.left = true;
        break;
    default:
        stock = Stock{};
        state_.phase = RunPhase::Map;
        break;
    }
}

void RunSteps::rewardChoice(const Choice& choice)
{
    const std::string id = choice.kind == ChoiceKind::SkipCards
                               ? ""
                               : state_.offer[static_cast<std::size_t>(
                                     choice.card)];
    if (choice.kind == ChoiceKind::TakeCard)
    {
        Rng none{0};
        carryOut(Outcome{OutcomeKind::AddCard, 0, id}, none, NO_CARD);
    }

    // From Chapter 31, a card packed goes to the end of the pack, drawing
    // no number
    if (choice.kind == ChoiceKind::PackCard)
    {
        state_.pack.push_back(id);
        add(EventKind::CardPacked, 0, id);
    }
    state_.offer.clear();
    state_.phase = RunPhase::Map;
}

void RunSteps::optionChoice(const Choice& choice)
{
    const DiscoveryDef* discovery =
        catalog_.findDiscovery(state_.discovery);
    const OptionDef& option =
        discovery->options[static_cast<std::size_t>(choice.target)];
    for (const Outcome& outcome : option.outcomes)
    {
        if (!carryOut(outcome, state_.stream, choice.card))
        {
            return;
        }
    }
    state_.discovery.clear();
    state_.stream = Rng{0};
    state_.phase = state_.offer.empty() ? RunPhase::Map : RunPhase::Reward;
}

void RunSteps::lose()
{
    add(EventKind::RunLost, 0);
    state_.phase = RunPhase::Lost;
    state_.offer.clear();
    state_.stock = Stock{};
    state_.discovery.clear();
    state_.stream = Rng{0};
}

void RunSteps::add(EventKind kind, int amount, const std::string& id)
{
    Event event;
    event.kind = kind;
    event.who = HERO;
    event.amount = amount;
    event.id = id;
    events_.push_back(event);
}

Rng rewardsStreamOf(std::uint32_t seed, int level, int column)
{
    return Rng(streamSeed(placeSeed(seed, level, column), Stream::Rewards));
}

std::vector<std::string> unbrokenFinds(const std::vector<Find>& finds)
{
    std::vector<std::string> ids;
    for (const Find& find : finds)
    {
        if (!find.broken)
        {
            ids.push_back(find.id);
        }
    }
    return ids;
}

std::vector<std::string> unplayed(const std::vector<std::string>& pack,
                                  const std::vector<int>& supplies,
                                  const std::vector<Event>& events)
{
    std::vector<std::string> left;
    for (std::size_t supply = 0; supply < pack.size(); ++supply)
    {
        bool played = false;
        for (const Event& event : events)
        {
            played = played ||
                     (supply < supplies.size() &&
                      event.kind == EventKind::Played &&
                      event.card.number == supplies[supply]);
        }
        if (!played)
        {
            left.push_back(pack[supply]);
        }
    }
    return left;
}

std::vector<std::size_t> unbrokenPlaces(const std::vector<Find>& finds)
{
    std::vector<std::size_t> places;
    for (std::size_t find = 0; find < finds.size(); ++find)
    {
        if (!finds[find].broken)
        {
            places.push_back(find);
        }
    }
    return places;
}

}
