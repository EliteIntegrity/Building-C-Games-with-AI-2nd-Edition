# Saves That Survive Change

For a game whose saves must still be carried on, or refused plainly,
after the game changes: a save that names what it was made with, an
answer for each kind of old save, and a rule for when the version goes
up. Made from the briefs for Wickdown's run, its review's fixes and
Wickstand's save, in Chapter 16 of *Building C++ Games with AI*, with
their game details turned into blanks.

---

For the contract brief:

> **Saving:** a [run]'s record says it's a [run]'s on its first line,
> then names the version of the rules and the fingerprint of the data it
> was made with. The game saves it after every choice, and loading
> replays it. A record of another version or other data changes nothing:
> none of its choices is made.

For the builder's brief:

> The save names the game's version. A save from an older version is
> [carried on / read for what it can keep / set aside], a save from a
> newer one or a damaged one is set aside with a clear message, and the
> game never fails to start because of its save. A save set aside is
> renamed beside it, never deleted. Write each save whole beside the old
> one, and swap it in only once it's written and closed. Test each case,
> in a folder of the tests' own.

For the standing orders:

> A change that could make an old record play differently raises
> [the version], in the same change, and says so in its report. The
> golden records are made again under the new version, and one made
> before the change is kept in [tests/records/old], with a test that it's
> set aside, never replayed.

---

- Decide each old save's answer before any code: carried on, set aside,
  or read for what it can keep.
- A save of choices is all or nothing. Check its names before its first
  choice, never partway.
- Never delete a player's save. Rename it, and say where it went.
- Keep a golden record that reaches every kind of choice, so a rule
  change shows in a test.
- Raise the version only for a change a replay could feel, since every
  rise sets aside every save.
