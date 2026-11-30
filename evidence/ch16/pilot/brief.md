Chapter 16's contract is in place: the run. New headers hold the map
(`Map.h`), the run's front (`Run.h`), its numbers (`Tuning.h`) and what
places do (`Outcome.h`). The run's choices and events join the shared
ones. `docs/DATA.md` adds two data files, and a mended form for each card.
There are new tests in `tests/contracts`.

From this chapter, three builders work at once, each in a working copy of
its own. You're building the run, and `AGENTS.md` says what you own.

- Make every test pass, the earlier ones included.
- Write the data a run needs, from the enemies there are now. In
  `encounters.json`, give each zone a fight and a hard fight, and give the
  cave a boss. Then add the design's four example discoveries, and mended
  forms for the three starting cards.
- Make the game a whole run: a title screen, the map, a screen for each
  kind of place, and the run's end with its expedition log. A run's fights
  use the card table there is now, since another builder is remaking it.
- Save the run after every choice, so the title screen can carry it on.
  After a fight, show what its end did, such as a find's healing, and show
  outcomes in the palette's colors.
- A fight on its own can take a card back, but a run allows none, so every
  play in a run stands, as the contract's test says.

`Fight.h` and `Run.h` have private parts you may add to. The contract check
hashes their whole text, so a change there changes their lines in the
contract's list too: make those changes with my OK, in the same change, and
name each in your report.
