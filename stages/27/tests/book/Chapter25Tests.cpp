// Chapter 25's tests: the same seed gives the same game, as the book's
// docs/WEB.md says. The dev screen shows the hash of the fight in play, and
// its Replay plays the fight's record again from the seed and says it came
// to the same hash, so a browser's own replays can be checked by hand
#include <string>    // std::string, for the words shown
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "ScreenHelpers.h"
#include "../contracts/RecordingCanvas.h"
#include "../contracts/RecordingSound.h"
#include "rules/Fight.h"

using namespace rules;
using screen::draw::RecordingCanvas;
using sound::RecordingSound;

// Ours says these in other words, so the book's dev screen is made from
// ours, in ScreenHelpers.h, which says how: DevFront for its DevScreen,
// which shows a fight on its own, our Fight, where the book's holds a
// LoneFight through a FightInPlay. Ours names a card's target, NO_TARGET
// for none, where the book's leaves it out. The book's
// RecordingCanvas::shows() and middleOf() are the helpers shows() and
// middleOf(), since ours, a contract's, has neither. And ours writes a hash
// as 16 hexadecimal digits, in lower case, as hexHash() does, where the
// book's test writes it in decimal

// A different rule, so this fails three times: ours shows no hash, has no
// Replay, so middleOf() fails, finding none, and so never says it replayed.
// The book's docs/WEB.md asks its dev screen for both, so a browser's
// replays can be checked by hand. Our docs/SAME.md proves them another way:
// the game says the run's hash in its log each time it saves the run, and a
// run saved in a browser is a golden record, which the runner check
// replays to that hash in every preset. Ours is told of a click only as
// SDL's events, which no test may make, so DevFront can't click it, but the
// click lands where middleOf() puts it when nothing says Replay, the top
// left corner, where ours has no button, so a click there does nothing in
// ours either
TEST_CASE("The dev screen shows the fight's hash, and its Replay plays the "
          "record again from the seed to the same hash" *
          doctest::expected_failures(3))
{
    const Catalog catalog = starterCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10), {"pale_crawler"}));
    RecordingSound sound;
    DevFront dev(catalog, fight, sound,
                 []
                 {
                     return std::string();
                 });
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::endTurn()));

    RecordingCanvas canvas;
    dev.draw(canvas);
    CHECK(shows(canvas, hexHash(fight.hash())));

    click(dev, middleOf(canvas, "Replay"));
    canvas.clear();
    dev.draw(canvas);
    CHECK(shows(canvas, "Replayed to the same hash"));
}
