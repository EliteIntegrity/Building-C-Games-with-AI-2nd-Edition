// Chapter 16's tests of a run's fights: each is an ordinary fight, made from
// the run's deck, health, finds and lamp, with its place's seed; the run
// makes the fight's choices and takes in its events; health carries over,
// and so does a broken find, but the deck and the Light don't; a fight
// lost loses the run, and the boss's, won, wins it; and every play in a run
// stands, since its fight allows no take-back. The rewards after a fight
// are in Chapter16RewardTests.cpp
#include <cstddef>      // std::size_t and std::ptrdiff_t, for counting
                        // events
#include <string>       // std::string, for events as text
#include <type_traits>  // std::is_same_v, for what the screens are handed
#include <vector>       // std::vector, for events, decks and finds
#include "doctest/doctest.h"
#include "Chapter11Helpers.h"
#include "Chapter16Helpers.h"

using namespace rules;
using P = PlaceKind;

// The fight setup the contract says a run makes for the fight on level 1
// of a line map, against these enemies, from this run's setup
static FightSetup fightFrom(const RunSetup& setup,
                            const std::vector<std::string>& enemies)
{
    FightSetup fight;
    fight.enemies = enemies;
    fight.deck = setup.deck;
    fight.health = setup.health;
    fight.maxHealth = setup.maxHealth;
    fight.light = setup.lamp;
    fight.seed = placeSeed(setup.seed, 1, BOSS_COLUMN);
    fight.shuffleDeck = setup.shuffleDeck;
    fight.finds = setup.finds;
    return fight;
}

// The last of these events, as many as there are of those
static std::vector<Event> lastOf(const std::vector<Event>& events,
                                 std::size_t count)
{
    REQUIRE(count <= events.size());
    return std::vector<Event>(
        events.end() - static_cast<std::ptrdiff_t>(count), events.end());
}

TEST_CASE("A run's fight is an ordinary fight, made from the run")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::HardFight}));
    setup.health = 40;
    setup.lamp = 5;
    setup.finds = {"glowstone", "old_helmet"};
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.fight() != nullptr);
    const Fight& fight = *run.fight();
    const FightState& state = fight.state();
    CHECK(fight.seed() == placeSeed(RUN_SEED, 1, BOSS_COLUMN));
    CHECK(state.health == 40);
    CHECK(state.maxHealth == 50);
    CHECK(state.light == 5);
    CHECK(state.guard == 6);   // the Old Helmet's
    REQUIRE(state.enemies.size() == 2);
    CHECK(state.enemies[0].id == "husk");
    CHECK(state.enemies[1].id == "husk");
    CHECK(fightDeck(fight) == starterDeck());
    CHECK(idsOf(state.hand) ==
          std::vector<std::string>{"pick_swing", "pick_swing", "pick_swing",
                                   "pick_swing", "brace"});
    CHECK(state.finds ==
          std::vector<Find>{{"glowstone"}, {"old_helmet"}});

    // It's the fight its setup makes, to the very hash, shuffled or not
    CHECK(fight.hash() ==
          Fight(catalog, fightFrom(setup, {"husk", "husk"})).hash());
    setup.shuffleDeck = true;
    Run shuffled(catalog, setup);
    choose(shuffled, Choice::path(BOSS_COLUMN));
    REQUIRE(shuffled.fight() != nullptr);
    CHECK(shuffled.fight()->hash() ==
          Fight(catalog, fightFrom(setup, {"husk", "husk"})).hash());
    CHECK(shuffled.state().phase == RunPhase::Fight);
}

TEST_CASE("In a fight, the run makes the fight's choices, and has its events")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap({P::HardFight}));
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.fight() != nullptr);

    // The fight's events as it started are the run's, after Moved
    const std::size_t started = run.fight()->events().size();
    REQUIRE(run.events().size() == 2 + started);
    CHECK(eventTexts(lastOf(run.events(), started)) ==
          eventTexts(run.fight()->events()));
    CHECK(run.events()[2].kind == EventKind::FightStarted);

    // and so are those of each choice it makes in the fight
    const std::vector<Event> made = choose(run, Choice::play(0, 0));
    CHECK(eventTexts(made) ==
          eventTexts(lastOf(run.fight()->events(), made.size())));
    CHECK(run.fight()->choices() ==
          std::vector<Choice>{Choice::play(0, 0)});
    CHECK(run.choices() == std::vector<Choice>{Choice::path(BOSS_COLUMN),
                                               Choice::play(0, 0)});

    // The dev screen's commands are the fight's choices too
    CHECK(eventTexts(choose(run, Choice::giveCard("long_pick"))) ==
          std::vector<std::string>{"CardAdded long_pick#10 hand"});
    CHECK(eventTexts(choose(run, Choice::setHealth(30, NO_TARGET))) ==
          std::vector<std::string>{"HealthSet 30"});

    // and what the fight refuses, the run does: a card it hasn't, or one
    // played at the dead husk
    CHECK(refuses(run, Choice::play(9, 0)));
    CHECK(refuses(run, Choice::play(0, 0)));
    CHECK(run.state().phase == RunPhase::Fight);
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("Health carries over, but a fight's cards and Light stay in it")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap());
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));

    // During the fight, the run's health is as it was as the fight began
    choose(run, Choice::setHealth(30, NO_TARGET));
    CHECK(run.fight()->state().health == 30);
    CHECK(run.state().health == 50);
    CHECK(run.view().health == 50);

    // A card added, and the Light raised, are the fight's alone
    choose(run, Choice::giveCard("brighten"));
    choose(run, Choice::play(5, NO_TARGET));
    CHECK(run.fight()->state().light == 9);
    choose(run, Choice::play(0, 0));
    REQUIRE(run.fight()->state().won);
    CHECK(run.state().health == 30);
    CHECK(run.state().deck == starterDeck());
    CHECK(run.state().lamp == 6);

    choose(run, Choice::skipCards());
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.fight() != nullptr);
    CHECK(run.fight()->state().health == 30);
    CHECK(run.fight()->state().maxHealth == 50);
    CHECK(run.fight()->state().light == 6);
    CHECK(fightDeck(*run.fight()) == starterDeck());
    CHECK(run.fight()->seed() == placeSeed(RUN_SEED, 2, BOSS_COLUMN));
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("A find that breaks in a fight stays broken, and is left out after")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap());
    setup.map.places[0].encounter = "upper_moth";
    setup.finds = {"lucky_carabiner", "glowstone"};
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));

    // At 1 health, the moth's dive would kill, but the Carabiner breaks
    choose(run, Choice::setHealth(1, NO_TARGET));
    choose(run, Choice::endTurn());
    REQUIRE(run.fight() != nullptr);
    CHECK(run.fight()->state().health == 1);
    CHECK(run.fight()->state().finds ==
          std::vector<Find>{{"lucky_carabiner", true}, {"glowstone"}});

    // Two Trim the Wicks draw two Pick Swings, which kill it
    choose(run, Choice::play(3, NO_TARGET));
    choose(run, Choice::play(3, NO_TARGET));
    choose(run, Choice::play(3, 0));
    choose(run, Choice::play(3, 0));
    REQUIRE(run.state().phase == RunPhase::Reward);
    CHECK(run.state().health == 1);
    const std::vector<Find> finds = {{"lucky_carabiner", true},
                                     {"glowstone"}};
    CHECK(run.state().finds == finds);
    CHECK(run.view().finds == finds);

    // The next fight brings only the finds that aren't broken
    choose(run, Choice::skipCards());
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.fight() != nullptr);
    CHECK(run.fight()->state().finds == std::vector<Find>{{"glowstone"}});
    CHECK(run.state().finds == finds);
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("A fight that's lost loses the run")
{
    Catalog catalog = chapter16Catalog();
    catalog.encounters["upper_brute"] =
        EncounterDef{"upper_brute", Zone::Upper, P::Fight, {"brute"}};
    RunSetup setup = runSetupWith(lineMap());
    setup.map.places[0].encounter = "upper_brute";
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    choose(run, Choice::setHealth(1, NO_TARGET));

    // The brute's Smash ends the fight, and with it the run
    const std::vector<Event> made = choose(run, Choice::endTurn());
    REQUIRE(made.size() >= 2);
    CHECK(made[made.size() - 2].kind == EventKind::FightLost);
    CHECK(runEventTexts(made) == std::vector<std::string>{"RunLost"});
    CHECK(run.state().phase == RunPhase::Lost);
    CHECK(run.state().health == 0);
    CHECK(run.state().silver == 50);
    REQUIRE(run.fight() != nullptr);
    CHECK(run.fight()->state().over);
    CHECK_FALSE(run.fight()->state().won);
    CHECK(refuses(run, Choice::endTurn()));
    CHECK(refuses(run, Choice::path(BOSS_COLUMN)));
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("The boss's fight, won, wins the run, with no reward")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap());
    setup.level = LEVELS;
    setup.column = BOSS_COLUMN;
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.fight() != nullptr);
    CHECK(run.fight()->seed() ==
          placeSeed(RUN_SEED, BOSS_LEVEL, BOSS_COLUMN));
    winFight(run);

    CHECK(run.state().phase == RunPhase::Won);
    const std::vector<std::string> all = runEventTexts(run.events(), true);
    REQUIRE(all.size() >= 2);
    CHECK(all[all.size() - 2] == "FightWon");
    CHECK(all.back() == "RunWon");
    CHECK(runEventTexts(run.events()) ==
          std::vector<std::string>{"RunStarted", "Moved 2", "RunWon"});
    CHECK(run.state().silver == 50);
    CHECK(run.state().offer.empty());
    CHECK(refuses(run, Choice::path(BOSS_COLUMN)));
    CHECK(refuses(run, Choice::takeCard(0)));
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("A fight can end as it starts, and its rewards come at once")
{
    // A find that deals 3 damage to every enemy as a fight starts kills a
    // husk before the first turn
    Catalog catalog = chapter16Catalog();
    FindDef cap;
    cap.id = "blasting_cap";
    cap.name = "Blasting Cap";
    cap.text = "Start each fight by dealing 3 damage to every enemy";
    cap.triggers = {Trigger{
        Moment::FightStart,
        {Effect{EffectKind::Damage, 3, 1, Target::AllEnemies}}}};
    catalog.finds[cap.id] = cap;
    RunSetup setup = runSetupWith(lineMap());
    setup.finds = {"blasting_cap"};
    Run run(catalog, setup);
    CHECK(chosen(run, Choice::path(BOSS_COLUMN)) ==
          std::vector<std::string>{"Moved 2", "SilverChanged 15",
                                   "CardsOffered 3"});
    REQUIRE(run.fight() != nullptr);
    CHECK(run.fight()->state().won);
    CHECK(run.state().phase == RunPhase::Reward);
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("Every play in a run stands, since its fight allows no take-back")
{
    // The dummy never moves, so a Pick Swing at it takes 5 of its 20
    // health, and draws no card, uses no random number and raises no Light:
    // a fight on its own could take it back
    Catalog catalog = chapter16Catalog();
    catalog.encounters["upper_dummy"] =
        EncounterDef{"upper_dummy", Zone::Upper, P::Fight, {"dummy"}};
    RunSetup setup = runSetupWith(lineMap());
    setup.map.places[0].encounter = "upper_dummy";
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));

    // The screens are handed the run's fight as a const Fight, which can
    // say why nothing can be taken back, but never take anything back
    static_assert(std::is_same_v<decltype(run.fight()), const Fight*>);
    const TakeBackRefusal stands{TakeBackReason::NotAllowed, Card{},
                                 "Every play in a run stands."};
    REQUIRE(run.fight() != nullptr);
    CHECK_FALSE(run.fight()->canTakeBack());
    CHECK(run.fight()->takeBackRefusal() == stands);
    choose(run, Choice::play(0, 0));
    REQUIRE(run.fight()->state().enemies.size() == 1);
    CHECK(run.fight()->state().enemies[0].health == 15);
    CHECK_FALSE(run.fight()->canTakeBack());
    CHECK(run.fight()->takeBackRefusal() == stands);

    // The same fight on its own takes that Pick Swing back, so it's the
    // run that refuses, not the card
    FightSetup alone = fightFrom(setup, {"dummy"});
    CHECK(alone.takeBacks);
    Fight lone(catalog, alone);
    REQUIRE(lone.apply(Choice::play(0, 0)));
    CHECK(lone.state().enemies[0].health == 15);
    REQUIRE(lone.canTakeBack());
    REQUIRE(lone.takeBack());
    CHECK(lone.state().enemies[0].health == 20);

    // With its takeBacks false, as the run's has it, it refuses, and is
    // otherwise the same fight, to the very hash
    alone.takeBacks = false;
    Fight strict(catalog, alone);
    REQUIRE(strict.apply(Choice::play(0, 0)));
    CHECK_FALSE(strict.canTakeBack());
    CHECK_FALSE(strict.takeBack());
    CHECK(strict.takeBackRefusal() == stands);
    CHECK(strict.state().enemies[0].health == 15);
    CHECK(strict.hash() == run.fight()->hash());

    // Another Pick Swing, and the turn's end, stand too, and the record
    // holds them, so a replay comes back to the dummy at 10
    choose(run, Choice::play(0, 0));
    choose(run, Choice::endTurn());
    CHECK(run.fight()->state().enemies[0].health == 10);
    CHECK(run.fight()->takeBackRefusal() == stands);
    CHECK(run.choices() ==
          std::vector<Choice>{Choice::path(BOSS_COLUMN), Choice::play(0, 0),
                              Choice::play(0, 0), Choice::endTurn()});
    Run again(catalog, setup);
    REQUIRE(replay(again, run.record()));
    REQUIRE(again.fight() != nullptr);
    CHECK(again.fight()->state().enemies[0].health == 10);
    CHECK(again.hash() == run.hash());
    checkRunEventsAddUp(run, setup);
}
