Chapter 7's contract is now in `src/rules` and `tests/`: random numbers that
come out the same everywhere, shuffling, Trim the Wick, the lamp, the Pale
Crawler's moves and intentions, losing, and records. `Rng.cpp` and `Hash.h`
are printed in the book, so use them as they are. Write the code behind the
other headers so every test passes, the earlier ones included, without
changing their public parts.

Then make the game a real fight: the starting deck, shuffled from a seed,
against the Pale Crawler. Show the Light, and show the Crawler's intention
the way `seenIntention()` says I can see it. When a fight ends, save its
record in a `saves` folder next to the program, in a file named after its
seed, and let me start a new fight with a new seed.
Give the runner a command that replays a record file and prints the fight's
final hash.
