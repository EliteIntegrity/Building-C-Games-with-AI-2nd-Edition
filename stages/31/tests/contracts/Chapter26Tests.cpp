// Chapter 26's tests of the bot's rules of thumb, as docs/BOT.md gives them:
// each of the ten, by its name, on Views made by hand, with the made-up
// cards and enemies of chapter26Catalog(); the first Choice where no rule
// picks; the leanings; and a bot that picks only from its list, and keeps
// nothing between Choices.
#include <cstddef>   // std::size_t, for places in lists
#include <iterator>  // std::begin and std::end, for the rules' order
#include <optional>  // std::optional, for a place's kind
#include <string>    // std::string, for the rules' names
#include <vector>    // std::vector, for hands, enemies and lists
#include "doctest/doctest.h"
#include "Chapter26Helpers.h"

using namespace rules;

namespace
{

// The catalog of made-up things every case here plays with
const Catalog& made()
{
    static const Catalog catalog = chapter26Catalog();
    return catalog;
}

// What the bot plays with this View, from the list legalIn() makes
Choice playsIn(const FightView& view)
{
    return bot::chooseInFight(view, legalIn(view, made()), made());
}

// An intention that shows nothing, of an enemy that won't move
const Intention STILL{};

// A Guard move of 5 that shows, which brings nothing
const Intention WAITS{MoveKind::Guard, 5};

// A place on the map's level 4, below the hero at level 3 in runIn()'s
// View, at this column, whose kind shows, or not
PlaceView below(int column, std::optional<PlaceKind> kind)
{
    return PlaceView{4, column, kind, {}};
}

}

TEST_CASE("The bot's ten rules are named, in the order it weighs them")
{
    using bot::Rule;
    const std::vector<Rule> order(std::begin(bot::RULES),
                                  std::end(bot::RULES));
    CHECK(order == std::vector<Rule>{Rule::Finish, Rule::Block, Rule::Ready,
                                     Rule::Hit, Rule::Light, Rule::Lean,
                                     Rule::Path, Rule::Suit, Rule::Camp,
                                     Rule::Option});
    const std::vector<std::string> names = {"finish", "block", "ready", "hit",
                                            "light",  "lean",  "path",  "suit",
                                            "camp",   "option"};
    for (std::size_t place = 0; place < order.size(); ++place)
    {
        CHECK(std::string(bot::ruleName(order[place])) == names[place]);
    }
}

TEST_CASE("finish: the cheapest attack that kills an enemy now")
{
    const FightView view = fightWith({"swing", "smash"},
                                     {seen("rat", 10, attack(4))});
    CHECK(playsIn(view) == Choice::play(1, 0));

    SUBCASE("Of two that kill, the cheapest")
    {
        FightView weak = view;
        weak.enemies[0].health = 4;
        CHECK(playsIn(weak) == Choice::play(0, 0));
    }
    SUBCASE("Guard counts with health, and Might, Shaken and Exposed with "
            "the hit")
    {
        FightView guarded = view;
        guarded.enemies[0].health = 4;
        guarded.enemies[0].guard = 2;
        CHECK(playsIn(guarded) == Choice::play(1, 0));
        guarded.statuses.might = 1;
        CHECK(playsIn(guarded) == Choice::play(0, 0));
        guarded.statuses.might = 0;
        guarded.enemies[0].statuses.exposed = 1;
        CHECK(playsIn(guarded) == Choice::play(0, 0));
        guarded.enemies[0].statuses.exposed = 0;
        guarded.enemies[0].guard = 0;
        guarded.statuses.shaken = 1;
        CHECK(playsIn(guarded) == Choice::play(1, 0));
    }
    SUBCASE("Before blocking what's coming")
    {
        const FightView coming = fightWith({"ward", "swing"},
                                           {seen("rat", 5, attack(4))});
        CHECK(playsIn(coming) == Choice::play(1, 0));
    }
    SUBCASE("A card played at no one kills each enemy it reaches")
    {
        const FightView two = fightWith(
            {"sweep"}, {seen("rat", 10, STILL), seen("rat", 4, STILL)});
        CHECK(playsIn(two) == Choice::play(0, NO_TARGET));
    }
    SUBCASE("A random enemy counts only when it's the only one alive")
    {
        const FightView alone = fightWith(
            {"toss"}, {seen("rat", 0, STILL), seen("rat", 3, STILL)});
        CHECK(playsIn(alone) == Choice::play(0, NO_TARGET));
        const FightView both = fightWith(
            {"toss"}, {seen("rat", 3, STILL), seen("rat", 3, STILL)});
        CHECK(playsIn(both) == Choice::endTurn());
    }
    SUBCASE("Only the effects that hold at the Light now count")
    {
        const FightView bright =
            fightWith({"night_blow"}, {seen("rat", 9, STILL)});
        CHECK(playsIn(bright) == Choice::endTurn());
        CHECK(playsIn(atLight(bright, 0)) == Choice::play(0, 0));
    }
}

TEST_CASE("block: when what's coming would hurt, the most Guard")
{
    const FightView view = fightWith({"swing", "ward", "wall"},
                                     {seen("ogre", 30, attack(7, 2))});
    CHECK(playsIn(view) == Choice::play(2, NO_TARGET));

    SUBCASE("Only when it's more than the Guard the hero has")
    {
        FightView guarded = view;
        guarded.guard = 13;
        CHECK(playsIn(guarded) == Choice::play(2, NO_TARGET));
        guarded.guard = 14;
        CHECK(playsIn(guarded) == Choice::play(0, 0));
    }
    SUBCASE("Of the Guard it can pay for, the most, the first of those tied")
    {
        FightView poor = view;
        poor.stamina = 1;
        CHECK(playsIn(poor) == Choice::play(1, NO_TARGET));
        const FightView two = fightWith({"ward", "ward"},
                                        {seen("rat", 10, attack(4))});
        CHECK(playsIn(two) == Choice::play(0, NO_TARGET));
    }
    SUBCASE("Every enemy's attack adds up, and nothing else comes")
    {
        FightView both = fightWith(
            {"swing", "wall"},
            {seen("rat", 10, attack(4)), seen("ogre", 30, attack(7, 2))});
        both.guard = 17;
        CHECK(playsIn(both) == Choice::play(1, NO_TARGET));
        const FightView still = fightWith(
            {"ward"}, {seen("ogre", 30, WAITS),
                       seen("wisp", 5, Intention{MoveKind::Trick}),
                       seen("rat", 10, STILL)});
        CHECK(playsIn(still) == Choice::endTurn());
    }
    SUBCASE("A number the Dim hides is the enemy's strongest attack")
    {
        FightView dim = atLight(
            fightWith({"wall"},
                      {seen("ogre", 30, Intention{MoveKind::Attack})}),
            2);
        dim.guard = 13;
        CHECK(playsIn(dim) == Choice::play(0, NO_TARGET));
        dim.guard = 14;
        CHECK(playsIn(dim) == Choice::endTurn());
    }
    SUBCASE("A move the Dark hides is its strongest attack, and the Dark's "
            "more")
    {
        FightView dark = atLight(
            fightWith({"wall"}, {seen("ogre", 30, Intention{.acts = true})}),
            0);
        dark.guard = 17;
        CHECK(playsIn(dark) == Choice::play(0, NO_TARGET));
        dark.guard = 18;
        CHECK(playsIn(dark) == Choice::endTurn());
    }
}

TEST_CASE("ready: Gear in play, or Might or Footing for the hero")
{
    CHECK(playsIn(fightWith({"swing", "rig"}, {seen("ogre", 30, WAITS)})) ==
          Choice::play(1, NO_TARGET));
    CHECK(playsIn(fightWith({"swing", "grit"}, {seen("ogre", 30, WAITS)})) ==
          Choice::play(1, NO_TARGET));
    CHECK(playsIn(fightWith({"rig", "ward"},
                            {seen("ogre", 30, attack(7, 2))})) ==
          Choice::play(1, NO_TARGET));
}

TEST_CASE("hit: the most harm on the enemy nearest death")
{
    const FightView view = fightWith(
        {"jab", "swing"}, {seen("rat", 10, STILL), seen("rat", 7, STILL)});
    CHECK(playsIn(view) == Choice::play(1, 1));

    SUBCASE("Nearest death counts Guard, and the leftmost of those tied")
    {
        FightView guarded = view;
        guarded.enemies[1].guard = 5;
        CHECK(playsIn(guarded) == Choice::play(1, 0));
        guarded.enemies[1].guard = 3;
        CHECK(playsIn(guarded) == Choice::play(1, 0));
    }
    SUBCASE("Bleed it would give counts as harm")
    {
        const FightView hooks = fightWith(
            {"swing", "hook"}, {seen("rat", 10, STILL), seen("rat", 7, STILL)});
        CHECK(playsIn(hooks) == Choice::play(1, 1));
    }
    SUBCASE("A card played at no one harms the enemy it reaches")
    {
        const FightView sweeps = fightWith(
            {"jab", "sweep"}, {seen("ogre", 30, WAITS), seen("rat", 9, STILL)});
        CHECK(playsIn(sweeps) == Choice::play(1, NO_TARGET));
    }
    SUBCASE("Only what it can pay for")
    {
        FightView poor = fightWith({"smash", "swing"},
                                   {seen("ogre", 30, WAITS)});
        poor.stamina = 1;
        CHECK(playsIn(poor) == Choice::play(1, 0));
    }
}

TEST_CASE("light: below MAX_LIGHT, a card that raises the Light")
{
    const FightView view = fightWith({"wick"}, {seen("ogre", 30, WAITS)});
    CHECK(playsIn(view) == Choice::play(0, NO_TARGET));
    CHECK(playsIn(atLight(view, 0)) == Choice::play(0, NO_TARGET));
    CHECK(playsIn(atLight(view, MAX_LIGHT)) == Choice::endTurn());
    CHECK(playsIn(fightWith({"snuff"}, {seen("ogre", 30, WAITS)})) ==
          Choice::endTurn());
    CHECK(playsIn(fightWith({"wick", "swing"}, {seen("ogre", 30, WAITS)})) ==
          Choice::play(1, 0));
}

TEST_CASE("With no rule to pick, the bot takes the first Choice in its list")
{
    const FightView view = fightWith({"snuff"}, {seen("ogre", 30, WAITS)});
    CHECK(playsIn(view) == Choice::endTurn());
    const std::vector<Choice> backwards = {Choice::play(0, NO_TARGET),
                                           Choice::endTurn()};
    CHECK(bot::chooseInFight(view, backwards, made()) ==
          Choice::play(0, NO_TARGET));

    RunView fighting = runIn(RunPhase::Fight, {"swing"});
    CHECK(bot::chooseInRun(fighting, {Choice::endTurn(), Choice::play(0, 0)},
                           made()) == Choice::endTurn());
}

TEST_CASE("The bot picks only from the list it's given")
{
    const FightView view = fightWith({"swing", "smash"},
                                     {seen("rat", 10, attack(4))});
    CHECK(bot::chooseInFight(view, {Choice::endTurn(), Choice::play(0, 0)},
                             made()) == Choice::play(0, 0));
    CHECK(bot::chooseInFight(view, {Choice::endTurn()}, made()) ==
          Choice::endTurn());
}

TEST_CASE("The same View and list give the same Choice, whatever came first")
{
    const FightView first = fightWith({"swing", "smash"},
                                      {seen("rat", 10, attack(4))});
    const FightView second = fightWith({"jab", "swing"},
                                       {seen("rat", 10, STILL),
                                        seen("rat", 7, STILL)});
    const Choice once = playsIn(first);
    for (int time = 0; time < 3; ++time)
    {
        CHECK(playsIn(second) == Choice::play(1, 1));
        CHECK(playsIn(first) == once);
    }
}

TEST_CASE("path: when hurt, a camp first; otherwise a fight; hidden places "
          "last")
{
    RunView view = runIn(RunPhase::Map, {"swing", "ward"});
    view.map = {below(1, PlaceKind::Camp), below(2, PlaceKind::Fight),
                below(3, PlaceKind::HardFight)};
    const std::vector<Choice> legal = {Choice::path(1), Choice::path(2),
                                       Choice::path(3)};
    CHECK(bot::chooseInRun(view, legal, made()) == Choice::path(2));
    view.health = 25;
    CHECK(bot::chooseInRun(view, legal, made()) == Choice::path(1));

    SUBCASE("A cache, then a discovery, then a trader")
    {
        view.health = 40;
        view.map = {below(1, PlaceKind::Trader),
                    below(2, PlaceKind::Discovery), below(3, PlaceKind::Cache)};
        CHECK(bot::chooseInRun(view, legal, made()) == Choice::path(3));
        view.map[2].kind = PlaceKind::HardFight;
        CHECK(bot::chooseInRun(view, legal, made()) == Choice::path(2));
        view.health = 25;
        CHECK(bot::chooseInRun(view, legal, made()) == Choice::path(2));
    }
    SUBCASE("A place the lamplight hides comes last")
    {
        view.health = 40;
        view.map = {below(1, std::nullopt), below(2, PlaceKind::HardFight),
                    below(3, std::nullopt)};
        CHECK(bot::chooseInRun(view, legal, made()) == Choice::path(2));
    }
}

TEST_CASE("suit: an attack while fewer than half the deck are, or else Guard")
{
    RunView view = runIn(RunPhase::Reward, {"swing", "ward", "ward", "ward"});
    view.offer = {"ward", "jab", "smash"};
    const std::vector<Choice> legal = {Choice::skipCards(), Choice::takeCard(0),
                                       Choice::takeCard(1),
                                       Choice::takeCard(2)};
    CHECK(bot::chooseInRun(view, legal, made()) == Choice::takeCard(2));

    SUBCASE("Guard once half the deck or more are attacks")
    {
        view.deck = {"swing", "ward"};
        view.offer = {"jab", "ward", "wall"};
        CHECK(bot::chooseInRun(view, legal, made()) == Choice::takeCard(2));
    }
    SUBCASE("Nothing, if nothing suits")
    {
        view.offer = {"ward", "wall", "grit"};
        CHECK(bot::chooseInRun(view, legal, made()) == Choice::skipCards());
    }
    SUBCASE("Damage counts what holds at the lamp's level")
    {
        view.offer = {"night_blow", "jab", "ward"};
        CHECK(bot::chooseInRun(view, legal, made()) == Choice::takeCard(1));
    }
    SUBCASE("At a trader, a find first, and then a card that suits")
    {
        RunView trader = runIn(RunPhase::Trader, view.deck);
        trader.stock.cards = {Ware{"ward", 40}, Ware{"smash", 60}};
        trader.stock.finds = {Ware{"old_helmet", 90}};
        CHECK(bot::chooseInRun(trader,
                               {Choice::moveOn(), Choice::buyCard(0),
                                Choice::buyCard(1), Choice::buyFind(0)},
                               made()) == Choice::buyFind(0));
        CHECK(bot::chooseInRun(trader,
                               {Choice::moveOn(), Choice::buyCard(0),
                                Choice::buyCard(1)},
                               made()) == Choice::buyCard(1));
        CHECK(bot::chooseInRun(trader, {Choice::moveOn(), Choice::buyCard(0)},
                               made()) == Choice::moveOn());
    }
}

TEST_CASE("camp: rest when hurt, else mend, else trim")
{
    RunView view = runIn(RunPhase::Camp, {"jab", "swing", "ward"});
    view.health = 33;
    const std::vector<Choice> legal = {Choice::rest(), Choice::mend(1),
                                       Choice::mend(2), Choice::trim()};
    CHECK(bot::chooseInRun(view, legal, made()) == Choice::rest());
    view.health = 34;
    CHECK(bot::chooseInRun(view, legal, made()) == Choice::mend(1));
    CHECK(bot::chooseInRun(view, {Choice::rest(), Choice::trim()}, made()) ==
          Choice::trim());
    CHECK(bot::chooseInRun(view, {Choice::rest()}, made()) == Choice::rest());
}

TEST_CASE("option: the first option, but when hurt, none that loses health")
{
    RunView view = runIn(RunPhase::Discovery, {"swing", "ward"});
    view.discovery = "fork";
    const std::vector<Choice> legal = {Choice::option(0), Choice::option(1),
                                       Choice::option(2)};
    CHECK(bot::chooseInRun(view, legal, made()) == Choice::option(0));
    view.health = 25;
    CHECK(bot::chooseInRun(view, legal, made()) == Choice::option(1));
}

TEST_CASE("lean: what it takes whenever it's offered, and never the others")
{
    RunView view = runIn(RunPhase::Reward, {"swing", "ward", "ward", "ward"});
    view.offer = {"smash", "ward", "jab"};
    const std::vector<Choice> legal = {Choice::skipCards(), Choice::takeCard(0),
                                       Choice::takeCard(1),
                                       Choice::takeCard(2)};
    CHECK(bot::chooseInRun(view, legal, made(), {{"ward"}, {}}) ==
          Choice::takeCard(1));
    CHECK(bot::chooseInRun(view, legal, made(), {{}, {"smash"}}) ==
          Choice::takeCard(2));
    CHECK(bot::chooseInRun(view, legal, made(), {{"ward"}, {"ward"}}) ==
          Choice::takeCard(0));

    SUBCASE("At a trader, before any find")
    {
        RunView trader = runIn(RunPhase::Trader, view.deck);
        trader.stock.cards = {Ware{"jab", 40}, Ware{"wall", 60}};
        trader.stock.finds = {Ware{"old_helmet", 90}};
        CHECK(bot::chooseInRun(trader,
                               {Choice::moveOn(), Choice::buyCard(0),
                                Choice::buyCard(1), Choice::buyFind(0)},
                               made(), {{"wall"}, {}}) == Choice::buyCard(1));
    }
    SUBCASE("At a discovery, an option that adds it, or never one")
    {
        RunView found = runIn(RunPhase::Discovery, view.deck);
        found.discovery = "fork";
        const std::vector<Choice> options = {
            Choice::option(0), Choice::option(1), Choice::option(2)};
        CHECK(bot::chooseInRun(found, options, made(), {{"smash"}, {}}) ==
              Choice::option(2));
        found.health = 25;
        CHECK(bot::chooseInRun(found, {Choice::option(0), Choice::option(2)},
                               made(), {{}, {"smash"}}) == Choice::option(0));
        CHECK(bot::chooseInRun(found, {Choice::option(2), Choice::option(0)},
                               made(), {{}, {"smash"}}) == Choice::option(0));
    }
}
