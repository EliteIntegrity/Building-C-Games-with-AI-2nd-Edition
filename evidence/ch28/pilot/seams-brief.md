Read `AGENTS.md` first, as always, and then `docs/HANDOFF.md`. Three builders worked on Wickdown at once tonight, each in a copy of its own: the Field Journal, what a player is told, and a better bot. Their branches merged into `pilot` with no conflicts, as `bfe3413`, but a clean merge can hide a failure where their work meets. Your job is the seams: make the merged game whole. Their reports are in `<book folder>\evidence\ch28\pilot`: `journal-report.md`, `words-report.md` and `bot-report.md`.

You work in `<book folder>\pilot`, on `pilot`, and you're the only builder at work, so you may edit the documents yourself. The owners table for the evening in `AGENTS.md` is now out of date: take it out.

- **Make every case pass,** on all four presets: the cases that needed two builders' code, such as a seen move's tip, and the two that play runs with the new bot. Find and fix whatever the merge hid.
- **One contract change, with my OK:** Chapter 23's test of the title on Windows counts 7 buttons, and the Field Journal adds an eighth. Make it 8, with the hash list rewritten.
- **My decisions on the builders' questions:**
  - The bot aims a card it plays for the Light or a draw at the enemy nearest death, as it aims its other attacks, and `docs/BOT.md` says so, with my OK.
  - The Light's words stay up until the next Light change or the end of the playing out, not only the beat's 450 ms.
  - The camp's mend page uses a small hook in the deck picker, `ButtonScreen.cpp`, rather than drawing its own copy.
  - Delete `src/screen/EnemyName.h`, point the screens at the words part, and fix the line of `docs/DECISIONS.md` that names it.
  - The lamp says "Light 6", without the band word, now that the bands are lit beside it.
- **The documents:** the words part in `AGENTS.md` and its READMEs, the handover, the journal's button in `src/screen/run/README.md`, and in `docs/BALANCE.md`, that the new bot still wins John's seed on level 13. Make the map again.

Before each change, write a test that fails without it, wherever the tests can reach. The golden batch is the bot's as merged; no other golden file may change. Run `.\check.ps1` at the end, the browser check among it. Don't commit. Report what the merge had hidden, what you changed, and what it said.
