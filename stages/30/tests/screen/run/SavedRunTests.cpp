// Our own tests, from Part 5's review, of what the title makes of the run's
// save as the game starts, through screen::run::savedRun(), which the game
// asks: a run saved by version 3 of the rules, as tests/records/old keeps
// one, is set aside on Windows byte for byte, and left in a browser's one
// slot, and a run saved by these rules with older data is refused and left
// as it is, each saying so on the title, which offers no Carry On. From
// Part 6's review, a finished run in the save goes in the expedition log
// if the log lacks it.
#include <cstdint>     // std::uint32_t, for a run's seed
#include <functional>  // std::function, for setting a save aside
#include <memory>      // std::unique_ptr, for a finished run
#include <vector>      // std::vector, for the expedition log
#include <optional>    // std::optional, for a save that may not be there
#include <string>      // std::string, for saves and notes
#include "doctest/doctest.h"
#include "platform/Saves.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "screen/run/EndScreens.h"
#include "screen/run/SavedRun.h"
#include "game/Version.h"
#include "../../contracts/Chapter25Helpers.h"
#include "../../contracts/Chapter30Helpers.h"
#include "../../contracts/DataHelpers.h"
#include "../../contracts/RecordingCanvas.h"

using namespace screen::run;
using screen::draw::RecordingCanvas;

namespace
{

// The run's save, as game::RUN_SAVE names it
const std::string RUN = "run.txt";

// What the game makes of a save from the real data, as it does as it
// starts, with this text in run.txt in this folder, and setting a save
// aside there as the game does on Windows, by renaming it, or not at all,
// as in a browser
SavedRun loaded(const std::string& folder, const std::string& text,
                bool setsAside)
{
    REQUIRE(platform::saveTextIn(folder, RUN, text) == "");
    const content::Content& data = realData();
    const auto setupFor = [&data](std::uint32_t seed)
    {
        return rules::newRun(data.catalog, data.tuning.run,
                             data.tuning.startingDeck,
                             data.tuning.startingHealth, seed,
                             data.fingerprint);
    };
    std::function<std::string(const std::string&)> setAside;
    if (setsAside)
    {
        setAside = [&folder](const std::string& name)
        {
            return platform::renameIn(folder, RUN, name);
        };
    }
    return savedRun(platform::loadTextIn(folder, RUN), data.catalog,
                    setupFor, setAside);
}

// This text with its spaces taken out, so wrapped lines can be matched
std::string unspaced(const std::string& text)
{
    std::string kept;
    for (const char letter : text)
    {
        if (letter != ' ')
        {
            kept += letter;
        }
    }
    return kept;
}

// Checks that the title, shown as the game shows it with what it made of
// the save, offers no Carry On, and draws the note, wrapped into lines
void checkTitle(const SavedRun& saved)
{
    TitleInfo info;
    info.canCarryOn = saved.run.has_value();
    info.note = saved.note;
    CHECK_FALSE(TitleScreen::buttons(info)[1].allowed);
    CHECK(TitleScreen::buttons(info)[1].label == "Carry On");
    TitleScreen title;
    RecordingCanvas canvas;
    title.draw(canvas, info);
    std::string drawn;
    for (const screen::draw::Call& call : canvas.calls())
    {
        if (call.kind == screen::draw::CallKind::Text)
        {
            drawn += call.text;
        }
    }
    CHECK(unspaced(drawn).find(unspaced(saved.note)) != std::string::npos);
}

}

TEST_CASE("A run saved by version 3 is set aside byte for byte, and the "
          "title says where")
{
    // tests/records/old keeps run-22 as version 3 saved it, the upgrade
    // Part 5 ships
    const std::string old = recordText("old/run-22-version-3.txt");
    const std::optional<rules::Record> record = rules::Record::fromText(old);
    REQUIRE(record.has_value());
    REQUIRE(record->version == 3);
    const std::string folder = freshFolder("saved_run_version_3");
    const SavedRun saved = loaded(folder, old, true);

    CHECK_FALSE(saved.run.has_value());
    CHECK(saved.note ==
          "The saved expedition was made with version 3 of the rules, and "
          "these are version 4, so it can't be carried on. It's kept in the "
          "saves folder as run-22-version-3.txt, and a new expedition "
          "starts afresh.");
    checkTitle(saved);

    // The run's save is gone, and the file set aside holds exactly its
    // bytes, and a new expedition's save is its own
    CHECK_FALSE(platform::loadTextIn(folder, RUN).has_value());
    CHECK(readText(folder + "/run-22-version-3.txt") == old);
    REQUIRE(platform::saveTextIn(folder, RUN, "run\n") == "");
    CHECK(readText(folder + "/run-22-version-3.txt") == old);
}

TEST_CASE("A run saved by version 3 in a browser is left in its slot, and "
          "the title says a new expedition saves over it")
{
    const std::string old = recordText("old/run-22-version-3.txt");
    const std::string folder = freshFolder("saved_run_version_3_browser");
    const SavedRun saved = loaded(folder, old, false);

    CHECK_FALSE(saved.run.has_value());
    CHECK(saved.note ==
          "The saved expedition was made with version 3 of the rules, and "
          "these are version 4, so it can't be carried on. A new expedition "
          "will save over it.");
    checkTitle(saved);
    CHECK(platform::loadTextIn(folder, RUN) == old);
    CHECK_FALSE(platform::loadTextIn(folder, "run-22-version-3.txt")
                    .has_value());
}

TEST_CASE("A run saved by these rules with older data is refused, and left "
          "as it is")
{
    // tests/records/old keeps run-22 as it was saved before Round 3's
    // changes, with this version of the rules and that data's fingerprint
    const std::string older = recordText("old/run-22-before-round-3.txt");
    const std::optional<rules::Record> record = rules::Record::fromText(older);
    REQUIRE(record.has_value());
    REQUIRE(record->version == rules::RULES_VERSION);
    REQUIRE(record->fingerprint != realData().fingerprint);
    const std::string folder = freshFolder("saved_run_older_data");
    const SavedRun saved = loaded(folder, older, true);

    CHECK_FALSE(saved.run.has_value());
    CHECK(saved.note == "The saved expedition is from another version of the "
                        "game or its data, so it can't be carried on.");
    checkTitle(saved);
    CHECK(platform::loadTextIn(folder, RUN) == older);
}

TEST_CASE("A run saved by these rules with this data is carried on")
{
    // The golden run's record, whose twenty choices leave it going
    const std::string text = recordText("run-22.txt");
    const std::string folder = freshFolder("saved_run_carried_on");
    const SavedRun saved = loaded(folder, text, true);

    REQUIRE(saved.run.has_value());
    CHECK(saved.run->choices().size() == 20);
    CHECK(saved.note.empty());
    CHECK(platform::loadTextIn(folder, RUN) == text);

    // From Part 6's review, a run still going is no expedition for the log
    CHECK_FALSE(saved.finished.has_value());
    CHECK(withFinishedRun({}, saved, game::VERSION).empty());
}

TEST_CASE("From Part 6's review, a finished run in the save that the "
          "expedition log lacks is added to it, once")
{
    const std::unique_ptr<rules::Run> run = finishedRun(3);
    const std::string folder = freshFolder("saved_run_finished");
    const SavedRun saved = loaded(folder, run->record().toText(), true);
    CHECK_FALSE(saved.run.has_value());
    REQUIRE(saved.finished.has_value());

    // The log the game kept before the run ended lacks it, so it's added,
    // newest first, as the run's end would have added it
    const Expedition expedition = expeditionOf(*run, game::VERSION);
    Expedition older = expedition;
    older.seed = 2;
    const std::vector<Expedition> log =
        withFinishedRun({older}, saved, game::VERSION);
    CHECK(log == std::vector<Expedition>{expedition, older});

    // and a log that has it, whichever version it names, keeps it once
    CHECK(withFinishedRun(log, saved, game::VERSION) == log);
    CHECK(withFinishedRun(log, saved, "0.9.9") == log);
}
