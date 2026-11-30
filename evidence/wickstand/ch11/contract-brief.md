Write the contract for Wickstand's Drip Bats and its rings of crawlers. They're the first things in the chamber that act on their own clock beside the crawlers, so they're where features start to meet: a bat's swoop crosses crawlers, rock and the lamp's light, and a ring fills the dark around the caver at once. So the contract's most important job is to say what happens when these meet everything else, and in what order, so that each meeting has one answer, written down and tested. As before, write the contract only: the public part of the rules' headers and the tests, with no code behind them.

Read `docs/DESIGN.md`, `docs/ARCHITECTURE.md` and `docs/DECISIONS.md` first. This chapter brings in, as the design gives them:
- the Drip Bats, in pairs: circling beyond the light's edge, taking turns, the tell before each swoop, the swoop's line, the spent flutter after it, the mate that takes the next turn when one dies, how many may be out at each time, and the first pair's banner;
- the rings of crawlers at 2:30, 5:00, 7:30 and 9:00: where they gather, how long they wait, and the rush;
- the schedule of what comes out of the dark, with the bats and rings in it, under the limit of 300.

Later chapters build on these names, so your contract must use them:
- `rules/world.h` gains the `bats`, each a plain struct with its own `id` for life, as the crawlers have.
- `rules/events.h` gains `BatTell`, `BatSwoop` and `Ring`, beside the events there.
- `rules/tuning.h` gains the bats' and the rings' numbers, each beside the design's words.

Then write the tests, quoting the design's sentences as before, with real numbers. Test the meetings: a swoop that reaches the wall or crosses a stalagmite, a bat over the rock, a bat killed by the pick while spent and while swooping, its mate's next turn, a ring that meets the wall, the hold for the cards in the middle of a tell or a swoop, and a swoop that crosses crawlers. And test the design's promise to the player: every swoop can be dodged, so a caver already walking across a swoop's path when it begins is never touched. Earlier tests must still compile and pass. The bats change every whole run, so say what happens to the golden runs' fingerprints and the game's version.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
