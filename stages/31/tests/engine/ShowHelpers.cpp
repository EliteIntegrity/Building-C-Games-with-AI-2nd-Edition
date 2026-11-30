// The helpers for our tests of the runner's show command, as ShowHelpers.h
// says.
#include "ShowHelpers.h"
#include <cstddef>     // std::size_t, for places
#include <cstdint>     // std::uint32_t, for seeds
#include <cstdlib>     // std::system, to run the runner
#include "doctest/doctest.h"
#include "rules/Card.h"
#include "../contracts/Chapter26Helpers.h"
#include "../contracts/DataHelpers.h"

// The runner this build made, with these words after it, given this
// record's text as record.txt in a folder of this name, made fresh in the
// build folder, and what it did. The line starts with a command of no
// quotes, so Windows' own command prompt keeps every quote after it
Shown runRunner(const std::string& words, const std::string& record,
                const std::string& name)
{
    const std::string folder = freshFolder(name);
    writeFile(folder, "record.txt", record);
    const std::string command =
        "cd . && \"" + std::string(RUNNER_PROGRAM) + "\" " + words + " \"" +
        folder + "/record.txt\" > \"" + folder + "/out.txt\" 2> \"" +
        folder + "/errors.txt\"";
    Shown shown;
    shown.code = std::system(command.c_str());
    shown.text = fileText(folder + "/out.txt");
    shown.errors = fileText(folder + "/errors.txt");
    return shown;
}

// runner show, given this record
Shown runShow(const rules::Record& record, const std::string& name)
{
    return runRunner("show", record.toText(), name);
}

// The run the game starts from this record's seed, with the real data, with
// the record's choices made in it
rules::Run replayed(const rules::Record& record)
{
    const content::Content& data = realData();
    rules::Run run(data.catalog,
                   rules::newRun(data.catalog, data.tuning.run,
                                 data.tuning.startingDeck,
                                 data.tuning.startingHealth, record.seed,
                                 data.fingerprint));
    REQUIRE(rules::replay(run, record));
    return run;
}

// The Field Journal the record's fights make, noted choice by choice
words::Journal journalOf(const rules::Record& record)
{
    const content::Content& data = realData();
    rules::Run run(data.catalog,
                   rules::newRun(data.catalog, data.tuning.run,
                                 data.tuning.startingDeck,
                                 data.tuning.startingHealth, record.seed,
                                 data.fingerprint));
    words::Journal journal;
    for (const rules::Choice& choice : record.choices)
    {
        const bool fighting = run.state().phase == rules::RunPhase::Fight &&
                              run.fight() != nullptr;
        const rules::FightView before =
            fighting ? run.fight()->view() : rules::FightView{};
        const std::size_t first = run.events().size();
        REQUIRE(run.apply(choice));
        const std::vector<rules::Event> made(
            run.events().begin() + static_cast<std::ptrdiff_t>(first),
            run.events().end());
        bool started = false;
        for (const rules::Event& event : made)
        {
            started = started || event.kind == rules::EventKind::FightStarted;
        }
        if ((fighting || started) && run.fight() != nullptr)
        {
            words::noteFight(journal, before, made, run.fight()->view(),
                             data.catalog);
        }
    }
    return journal;
}

// A choice as a run's record writes it, as its line, such as "play 0 1"
std::string lineOf(const rules::Choice& choice)
{
    rules::Record record;
    record.run = true;
    record.choices = {choice};
    return linesOf(record.toText()).back();
}

// The text with no spaces or line ends at its start or end
std::string trimmed(const std::string& text)
{
    const std::size_t first = text.find_first_not_of(" \r\n");
    if (first == std::string::npos)
    {
        return "";
    }
    return text.substr(first, text.find_last_not_of(" \r\n") - first + 1);
}

// Whether the text has this line, with nothing else on it but spaces
bool hasLine(const std::string& text, const std::string& line)
{
    for (const std::string& had : linesOf(text))
    {
        if (trimmed(had) == line)
        {
            return true;
        }
    }
    return false;
}

// The lines of a section of what show printed: those after the line that
// starts with its heading, up to the first blank line
std::vector<std::string> section(const std::string& text,
                                 const std::string& heading)
{
    std::vector<std::string> lines;
    bool in = false;
    for (const std::string& line : linesOf(text))
    {
        if (in && trimmed(line).empty())
        {
            break;
        }
        if (in)
        {
            lines.push_back(line);
        }
        in = in || line.rfind(heading, 0) == 0;
    }
    return lines;
}

// The choices show listed, each as the record line it starts with, which
// ends where two spaces do
std::vector<std::string> choicesIn(const std::string& text)
{
    std::vector<std::string> lines;
    for (const std::string& line : section(text, "Your choices"))
    {
        const std::string choice = trimmed(line);
        lines.push_back(trimmed(choice.substr(0, choice.find("  "))));
    }
    return lines;
}

// The first record of a run the bot played, from a seed from 1 to 10, cut
// short where its run first passes this test, from no choices up, or
// nothing if no run does
std::optional<rules::Record> firstWhere(
    const std::function<bool(const rules::Run&)>& wanted)
{
    for (std::uint32_t seed = 1; seed <= 10; ++seed)
    {
        const Played played = playByBot(seed);
        rules::Record record = played.record;
        record.choices.clear();
        rules::Run run = replayed(record);
        for (const rules::Choice& choice : played.record.choices)
        {
            if (wanted(run))
            {
                return record;
            }
            REQUIRE(run.apply(choice));
            record.choices.push_back(choice);
        }
        if (wanted(run))
        {
            return record;
        }
    }
    return std::nullopt;
}

// Whether the run is in a fight still going, with this View
bool fighting(const rules::Run& run,
              const std::function<bool(const rules::FightView&)>& wanted)
{
    return run.view().phase == rules::RunPhase::Fight &&
           run.fight() != nullptr && !run.fight()->view().over &&
           wanted(run.fight()->view());
}

// Whether anyone in the fight has a status
bool anyStatus(const rules::FightView& view)
{
    bool any = view.statuses != rules::StatusPoints{};
    for (const rules::EnemyView& enemy : view.enemies)
    {
        any = any || (enemy.health > 0 && enemy.statuses !=
                                              rules::StatusPoints{});
    }
    return any;
}

// The record of the bot's first fight, from its start, with the hero's
// health set to its most before each turn's end, until the Light is 0
rules::Record darkFight()
{
    std::optional<rules::Record> found = firstWhere(
        [](const rules::Run& run)
        {
            return fighting(run, [](const rules::FightView&)
                            { return true; });
        });
    REQUIRE(found.has_value());
    rules::Record record = *found;
    rules::Run run = replayed(record);
    while (run.fight()->view().light > 0 && !run.fight()->view().over)
    {
        for (const rules::Choice& choice :
             {rules::Choice::setHealth(run.fight()->view().maxHealth,
                                       rules::NO_TARGET),
              rules::Choice::endTurn()})
        {
            REQUIRE(run.apply(choice));
            record.choices.push_back(choice);
        }
    }
    return record;
}

// From Chapter 27's Round 1: the first fight, as darkFight() plays it, until
// the cold has set in, as ShowHelpers.h says
rules::Record coldFight()
{
    std::optional<rules::Record> found = firstWhere(
        [](const rules::Run& run)
        {
            return fighting(run, [](const rules::FightView&)
                            { return true; });
        });
    REQUIRE(found.has_value());
    rules::Record record = *found;
    rules::Run run = replayed(record);
    while (run.fight()->view().turn <= rules::COLD_TURN &&
           !run.fight()->view().over)
    {
        for (const rules::Choice& choice :
             {rules::Choice::setHealth(run.fight()->view().maxHealth,
                                       rules::NO_TARGET),
              rules::Choice::endTurn()})
        {
            REQUIRE(run.apply(choice));
            record.choices.push_back(choice);
        }
    }
    return record;
}

// The record of the bot's first fight, from its start, where the dev
// screen gives the hero the first Gear card, by id, it has the Stamina for,
// which it then plays, so it's in play. The bot never takes one in the
// first ten seeds' runs
rules::Record gearFight()
{
    std::optional<rules::Record> found = firstWhere(
        [](const rules::Run& run)
        {
            return fighting(run, [](const rules::FightView&)
                            { return true; });
        });
    REQUIRE(found.has_value());
    rules::Record record = *found;
    rules::Run run = replayed(record);
    for (const auto& [id, def] : realData().catalog.cards)
    {
        if (def.kind != rules::CardKind::Gear ||
            def.cost > run.fight()->view().stamina)
        {
            continue;
        }
        const int place = static_cast<int>(run.fight()->view().hand.size());
        for (const rules::Choice& choice :
             {rules::Choice::giveCard(id),
              rules::Choice::play(place, rules::needsTarget(def)
                                             ? 0
                                             : rules::NO_TARGET)})
        {
            REQUIRE(run.apply(choice));
            record.choices.push_back(choice);
        }
        break;
    }
    REQUIRE_FALSE(run.fight()->view().inPlay.empty());
    return record;
}
