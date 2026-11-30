// Our own tests of the runner's show command: that every choice it lists is
// one the run allows, written as its record writes it, and replays; that it
// says what the screens' tips say; that a fight in the Dark shows no more
// than the card table would; and that the same record always shows the same
// text.
#include <cstddef>     // std::size_t, for places and counts
#include <cstdint>     // std::uint32_t, for seeds
#include <cstdio>      // std::snprintf, for a hash as text
#include <optional>    // std::optional, for a state no run reached
#include <string>      // std::string, for records and what was shown
#include <vector>      // std::vector, for lines and choices
#include "doctest/doctest.h"
#include "rules/Choice.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "rules/RunView.h"
#include "rules/View.h"
#include "screen/table/Tips.h"
#include "words/Words.h"
#include "ShowHelpers.h"
#include "../contracts/Chapter26Helpers.h"
#include "../contracts/DataHelpers.h"

namespace
{

// Every tip the card table has for this fight's View, as its words: each
// enemy's intention and statuses, your statuses, finds and Gear, the
// Light, your Guard, Stamina and health, from Chapter 28 with the intentions
// said with this Field Journal
std::vector<std::string> tipsOf(const rules::FightView& view,
                                const words::Journal& journal)
{
    using Tip = screen::table::Tip;
    std::vector<Tip> tips = {Tip{Tip::Kind::Light}, Tip{Tip::Kind::Guard},
                             Tip{Tip::Kind::Stamina},
                             Tip{Tip::Kind::Health}};
    for (const rules::Status status : rules::STATUSES)
    {
        if (view.statuses[status] > 0)
        {
            tips.push_back(Tip{Tip::Kind::Status, rules::HERO, status});
        }
    }
    for (std::size_t place = 0; place < view.enemies.size(); ++place)
    {
        const rules::EnemyView& enemy = view.enemies[place];
        if (enemy.health <= 0)
        {
            continue;
        }
        tips.push_back(Tip{Tip::Kind::Intention, static_cast<int>(place)});
        for (const rules::Status status : rules::STATUSES)
        {
            if (enemy.statuses[status] > 0)
            {
                tips.push_back(Tip{Tip::Kind::Status,
                                   static_cast<int>(place), status});
            }
        }
    }
    for (std::size_t place = 0; place < view.finds.size(); ++place)
    {
        tips.push_back(Tip{Tip::Kind::Find, static_cast<int>(place)});
    }
    for (std::size_t place = 0; place < view.inPlay.size(); ++place)
    {
        tips.push_back(Tip{Tip::Kind::Gear, static_cast<int>(place)});
    }
    std::vector<std::string> words;
    for (const Tip& tip : tips)
    {
        words.push_back(screen::table::tipText(tip, view, realData().catalog,
                                               journal));
    }
    return words;
}

// Checks that show printed every tip the card table has for the fight the
// record's run is in, each on a line of its own, from Chapter 28 with the
// Field Journal the record's own fights make, and each card in the hand
// with its name and its text
void checkFightWords(const rules::Record& record, const std::string& name)
{
    const rules::Run run = replayed(record);
    const rules::FightView view = run.fight()->view();
    const Shown shown = runShow(record, name);
    REQUIRE(shown.code == 0);
    CAPTURE(shown.text);
    for (const std::string& tip : tipsOf(view, journalOf(record)))
    {
        CAPTURE(tip);
        CHECK_FALSE(tip.empty());
        CHECK(hasLine(shown.text, tip));
    }
    const std::vector<std::string> hand = section(shown.text, "Your hand");
    REQUIRE(hand.size() == view.hand.size());
    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        const rules::CardDef* def =
            realData().catalog.findCard(view.hand[place].id);
        REQUIRE(def != nullptr);
        CHECK(hand[place].find(def->name) != std::string::npos);
        CHECK(hand[place].find(def->text) != std::string::npos);
    }
}

// The hash of the run this record replays to, as the runner prints it
std::string hashOf(const rules::Record& record)
{
    char text[17];
    std::snprintf(text, sizeof text, "%016llx",
                  static_cast<unsigned long long>(replayed(record).hash()));
    return text;
}

// Checks that show lists exactly the run's allowed() choices, as the record
// writes them, and that each, added to the record, is accepted and
// replays: every one in the test, and the first and the last by the
// runner's run command too
void checkChoices(const rules::Record& record, const std::string& name)
{
    const Shown shown = runShow(record, name);
    REQUIRE(shown.code == 0);
    CAPTURE(shown.text);
    std::vector<std::string> allowed;
    for (const rules::Choice& choice : replayed(record).allowed())
    {
        allowed.push_back(lineOf(choice));
    }
    const std::vector<std::string> listed = choicesIn(shown.text);
    CHECK(listed == allowed);
    for (std::size_t place = 0; place < listed.size(); ++place)
    {
        const std::string text = record.toText() + listed[place] + "\n";
        const std::optional<rules::Record> longer =
            rules::Record::fromText(text);
        REQUIRE(longer.has_value());
        REQUIRE(longer->choices.size() == record.choices.size() + 1);
        CHECK(lineOf(longer->choices.back()) == listed[place]);
        const std::string hash = hashOf(*longer);
        if (place == 0 || place + 1 == listed.size())
        {
            const Shown ran = runRunner("run", text, name + "_run");
            CHECK(ran.code == 0);
            CHECK(trimmed(ran.text) == hash);
        }
    }
}

// The phases a bot's runs reach, other than a fight's, that offer choices
const rules::RunPhase PLACES[] = {rules::RunPhase::Map,
                                  rules::RunPhase::Reward,
                                  rules::RunPhase::Camp,
                                  rules::RunPhase::Trader,
                                  rules::RunPhase::Discovery};

// The first record of a bot's run that's in this phase, past level 1
rules::Record firstIn(rules::RunPhase phase)
{
    const std::optional<rules::Record> found = firstWhere(
        [phase](const rules::Run& run)
        {
            return run.view().phase == phase && run.view().level > 1;
        });
    REQUIRE(found.has_value());
    return *found;
}

}

TEST_CASE("runner show lists every legal choice as the record writes it, "
          "and each one, added to the record, replays")
{
    rules::Record start = playByBot(1).record;
    start.choices.clear();
    checkChoices(start, "show_choices_start");
    const std::optional<rules::Record> fight = firstWhere(
        [](const rules::Run& run)
        {
            return fighting(run, [](const rules::FightView& view)
                            { return view.turn >= 2; });
        });
    REQUIRE(fight.has_value());
    checkChoices(*fight, "show_choices_fight");
    for (const rules::RunPhase phase : PLACES)
    {
        CAPTURE(static_cast<int>(phase));
        checkChoices(firstIn(phase), "show_choices_place");
    }
}

TEST_CASE("runner show says the card table's tips' words for a fight: the "
          "intentions, statuses, finds, Gear, Light, Guard, Stamina and "
          "health, and each card in the hand")
{
    const std::optional<rules::Record> statuses = firstWhere(
        [](const rules::Run& run) { return fighting(run, anyStatus); });
    const std::optional<rules::Record> finds = firstWhere(
        [](const rules::Run& run)
        {
            return fighting(run, [](const rules::FightView& view)
                            { return !view.finds.empty(); });
        });
    REQUIRE(statuses.has_value());
    REQUIRE(finds.has_value());
    checkFightWords(*statuses, "show_words_statuses");
    checkFightWords(gearFight(), "show_words_gear");
    checkFightWords(*finds, "show_words_finds");
}

TEST_CASE("A fight in the Dark shows no more than the card table would")
{
    const rules::Record record = darkFight();
    const rules::Run run = replayed(record);
    const rules::FightView view = run.fight()->view();
    REQUIRE(view.visibility == rules::Visibility::Dark);
    REQUIRE_FALSE(view.over);
    checkFightWords(record, "show_dark");

    // Nothing about an enemy names a move, or says what it will deal
    const Shown shown = runShow(record, "show_dark");
    const std::vector<std::string> enemies =
        section(shown.text, "Enemies");
    REQUIRE_FALSE(enemies.empty());
    for (const std::string& line : enemies)
    {
        CAPTURE(line);
        CHECK(line.find("will hit you") == std::string::npos);
        for (const rules::EnemyView& enemy : view.enemies)
        {
            const rules::EnemyDef* def =
                realData().catalog.findEnemy(enemy.id);
            REQUIRE(def != nullptr);
            for (const rules::MoveDef& move : def->moves)
            {
                CHECK(line.find(move.name) == std::string::npos);
            }
        }
    }
}

TEST_CASE("Between fights, runner show says your health, silver, deck and "
          "finds, and the map only as far as the lamplight reaches")
{
    const std::optional<rules::Record> found = firstWhere(
        [](const rules::Run& run)
        {
            return run.view().phase == rules::RunPhase::Map &&
                   !run.view().finds.empty();
        });
    REQUIRE(found.has_value());
    const rules::RunView view = replayed(*found).view();
    const Shown shown = runShow(*found, "show_map");
    REQUIRE(shown.code == 0);
    CAPTURE(shown.text);
    CHECK(shown.text.find(std::to_string(view.health) + " of " +
                          std::to_string(view.maxHealth) + " health") !=
          std::string::npos);
    CHECK(shown.text.find(std::to_string(view.silver) + " silver") !=
          std::string::npos);
    const rules::Catalog& catalog = realData().catalog;
    for (const std::string& id : view.deck)
    {
        CHECK(shown.text.find(catalog.findCard(id)->text) !=
              std::string::npos);
    }
    for (const rules::Find& find : view.finds)
    {
        const rules::FindDef* def = catalog.findFind(find.id);
        CHECK(hasLine(shown.text, def->name + ": " + def->text +
                                      (find.broken ? ". It has broken."
                                                   : ".")));
    }

    // Each level below the hero has a line, with a place for each of its
    // places, and a kind only where the View shows one
    const std::vector<std::string> map = section(shown.text, "The map");
    for (const rules::PlaceView& place : view.map)
    {
        if (place.level <= view.level)
        {
            continue;
        }
        const std::string level = "Level " + std::to_string(place.level);
        std::string line;
        for (const std::string& had : map)
        {
            line = trimmed(had).rfind(level + ",", 0) == 0 ? had : line;
        }
        CAPTURE(place.level);
        CAPTURE(place.column);
        REQUIRE_FALSE(line.empty());
        const std::string hidden = std::to_string(place.column) + " ?";
        CHECK((line.find(hidden) != std::string::npos) ==
              !place.kind.has_value());
    }
}

TEST_CASE("At a place, runner show says what it offers")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Record reward = firstIn(rules::RunPhase::Reward);
    const Shown rewardShown = runShow(reward, "show_reward");
    for (const std::string& id : replayed(reward).view().offer)
    {
        CHECK(rewardShown.text.find(catalog.findCard(id)->text) !=
              std::string::npos);
    }
    const rules::Record trader = firstIn(rules::RunPhase::Trader);
    const rules::RunView traderView = replayed(trader).view();
    const Shown traderShown = runShow(trader, "show_trader");
    for (const rules::Ware& ware : traderView.stock.cards)
    {
        CHECK(traderShown.text.find(catalog.findCard(ware.id)->text) !=
              std::string::npos);
    }
    for (const rules::Ware& ware : traderView.stock.finds)
    {
        CHECK(traderShown.text.find(catalog.findFind(ware.id)->text) !=
              std::string::npos);
    }
    const rules::Record discovery = firstIn(rules::RunPhase::Discovery);
    const rules::DiscoveryDef* def =
        catalog.findDiscovery(replayed(discovery).view().discovery);
    REQUIRE(def != nullptr);
    const Shown discoveryShown = runShow(discovery, "show_discovery");
    CHECK(discoveryShown.text.find(def->name) != std::string::npos);
    for (const rules::OptionDef& option : def->options)
    {
        CHECK(discoveryShown.text.find(option.text) != std::string::npos);
    }
}

TEST_CASE("When the run has ended, runner show says so, and how, and lists "
          "no choices")
{
    for (const std::uint32_t seed : {1u, 2u, 3u})
    {
        const Played played = playByBot(seed);
        REQUIRE_FALSE(played.stopped);
        const Shown shown = runShow(played.record, "show_ended");
        REQUIRE(shown.code == 0);
        CAPTURE(shown.text);
        const bool won = played.phase == rules::RunPhase::Won;
        CHECK(shown.text.find(won ? "The run has ended: you won"
                                  : "The run has ended: you lost") !=
              std::string::npos);
        CHECK(choicesIn(shown.text).empty());
    }
}

TEST_CASE("A fight in the cold shows it, as the card table's tips do")
{
    const rules::Record record = coldFight();
    const rules::FightView view = replayed(record).fight()->view();
    REQUIRE(view.turn > rules::COLD_TURN);
    REQUIRE_FALSE(view.over);
    checkFightWords(record, "show_cold");
    const Shown shown = runShow(record, "show_cold_words");
    CHECK(shown.text.find("The cold has set in") != std::string::npos);
}

TEST_CASE("The same record always shows the same text, wherever it's kept")
{
    const rules::Record record = darkFight();
    const Shown first = runShow(record, "show_same_a");
    const Shown second = runShow(record, "show_same_b");
    REQUIRE(first.code == 0);
    CHECK_FALSE(first.text.empty());
    CHECK(first.text == second.text);
    CHECK(runShow(record, "show_same_a").text == first.text);
}

TEST_CASE("runner show refuses a record that isn't a run's, or one whose "
          "run refuses a choice")
{
    rules::Record record = playByBot(1).record;
    record.choices.resize(3);
    record.choices.push_back(rules::Choice::trim());
    const Shown refused = runShow(record, "show_refused");
    CHECK(refused.code != 0);
    CHECK(refused.errors.find("refused choice 4 of 4") != std::string::npos);
    const Shown fight = runRunner("show", "version 3\nseed 7\nend\n",
                                  "show_fight_record");
    CHECK(fight.code != 0);
}

TEST_CASE("runner show says what changed the Light under the lamp, in "
          "order, only after a choice that changed it")
{
    // The events of the run's last choice, as far back as the last Played,
    // or for an ended turn, the last TurnEnded
    const auto lastOf = [](const rules::Run& run, rules::EventKind from)
    {
        const std::vector<rules::Event>& events = run.events();
        std::size_t at = events.size();
        while (at > 0 && events[at - 1].kind != from)
        {
            --at;
        }
        return std::vector<rules::Event>(
            events.begin() + static_cast<std::ptrdiff_t>(at > 0 ? at - 1 : 0),
            events.end());
    };
    const auto changes = [](const std::vector<rules::Event>& events)
    {
        std::size_t count = 0;
        for (const rules::Event& event : events)
        {
            count += event.kind == rules::EventKind::LightChanged ? 1 : 0;
        }
        return count;
    };
    const auto lastIs = [](const rules::Run& run, rules::ChoiceKind kind)
    {
        return !run.choices().empty() && run.choices().back().kind == kind &&
               fighting(run, [](const rules::FightView& view)
                        { return view.turn >= 2; });
    };

    // A card played that left the Light as it was says nothing of it
    const std::optional<rules::Record> still = firstWhere(
        [&](const rules::Run& run)
        {
            return lastIs(run, rules::ChoiceKind::Play) &&
                   changes(lastOf(run, rules::EventKind::Played)) == 0;
        });
    REQUIRE(still.has_value());
    const Shown quiet = runShow(*still, "show_light_still");
    REQUIRE(quiet.code == 0);
    CHECK(quiet.text.find("What changed the Light") == std::string::npos);

    // An ended turn says why the Light fell, under the lamp's tip, in the
    // order the changes came
    const std::optional<rules::Record> ended = firstWhere(
        [&](const rules::Run& run)
        {
            return lastIs(run, rules::ChoiceKind::EndTurn) &&
                   changes(lastOf(run, rules::EventKind::TurnEnded)) > 0;
        });
    REQUIRE(ended.has_value());
    const rules::Run run = replayed(*ended);
    const rules::FightView view = run.fight()->view();
    std::vector<std::string> expected = {
        words::lightWords(view), "What changed the Light in your last choice:"};
    for (const rules::Event& event :
         lastOf(run, rules::EventKind::TurnEnded))
    {
        if (event.kind == rules::EventKind::LightChanged)
        {
            expected.push_back(
                words::lightChangeWords(event, view, realData().catalog));
        }
    }
    const Shown told = runShow(*ended, "show_light_fell");
    REQUIRE(told.code == 0);
    std::vector<std::string> lamp;
    for (const std::string& line : section(told.text, "The lamp"))
    {
        lamp.push_back(trimmed(line));
    }
    CHECK(lamp == expected);
}
