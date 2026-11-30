Read `AGENTS.md` first, as always, and then `docs/HANDOFF.md`. This job gives the runner a way to show a run as a player sees it, so that a fresh instance can play the game through the runner, one choice at a time, and say why it makes each, as the end of Chapter 26 does.

You work in `C:\LCPPBBG\WITH AI\pilot`, on the branch `pilot`, and you're the only builder at work, so you may edit the documents yourself.

- **`runner show <record>`** plays the record and shows the run as it stands at its end: in a fight, your health, Guard, Stamina, hand, piles, statuses, the Light, and each enemy with what it will do as far as the light shows; between fights, your health, silver, deck, finds and the map as far as the lamp reaches; and at a place, what it offers. It shows only what the screens show, read through the Views, never the state behind them.
- **Then the legal choices,** from `allowed()`, each written exactly as the record writes it, such as `path 2`, `play 0 1` or `end`, so that adding one line to the record makes that choice. Say plainly when the run has ended, and how.
- **Words a player can read.** Each card, enemy move, status and find shows the words the screens' tips give it, so a player who has never seen the game can choose.
- **Tests:** every choice `show` lists, added to the record, is accepted and replays; a fight in the Dark shows no more than the screen would; and the same record always shows the same text.

Before each change, write a test that fails without it. Nothing may change a run: no golden record's hash may change. Keep the one command passing on all four presets, make the map again, and bring the runner's README, `AGENTS.md` and the handover up to date, trimming each to stay within its limit. Don't commit. Report what you changed, an example of `show` in a fight and on the map, and anything you'd like decided.
