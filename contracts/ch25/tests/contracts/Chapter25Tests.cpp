// Chapter 25's tests: the same seed gives the same game, as docs/WEB.md
// says. The dev screen shows the hash of the fight in play, and its Replay
// plays the fight's record again from the seed and says it came to the
// same hash, so a browser's own replays can be checked by hand
#include <string>    // std::string and std::to_string, for the words shown
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "../screen/RecordingCanvas.h"
#include "../sound/RecordingSound.h"
#include "screen/FightHolder.h"
#include "screen/FightInPlay.h"
#include "screen/dev/DevScreen.h"

using namespace rules;

TEST_CASE("The dev screen shows the fight's hash, and its Replay plays the "
          "record again from the seed to the same hash")
{
    const Catalog catalog = starterCatalog();
    screen::LoneFight fight(catalog,
                            setupWith(copies("brace", 10), {"pale_crawler"}));
    screen::FightInPlay play(fight);
    RecordingSound sound;
    screen::dev::DevScreen dev(catalog, play, sound,
                               []
                               {
                                   return std::string();
                               });
    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.apply(Choice::endTurn()));

    RecordingCanvas canvas;
    dev.draw(canvas);
    CHECK(canvas.shows(std::to_string(fight.fight()->hash())));

    click(dev, canvas.middleOf("Replay"));
    canvas.clear();
    dev.draw(canvas);
    CHECK(canvas.shows("Replayed to the same hash"));
}
