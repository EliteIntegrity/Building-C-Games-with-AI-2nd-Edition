Chapter 19 merged the run, the card table and the content, so the game is
whole. Two builders now work at once, each in a working copy of its own.
You're working where the halves meet, and the other builder is writing
data. Yours is everything outside `data/` except the contracts. Anything
for `AGENTS.md` or `docs/` goes in your report. The three builders'
reports and my reviews are in `C:\LCPPBBG\WITH AI\evidence\ch16\pilot`,
`ch17\pilot` and `ch18\pilot`: read them first.

- The merge was clean, but one test now fails: "After a hard fight come
  more silver, a find, and the offer", where `run.canApply()` refuses a
  choice in `tests/contracts/Chapter16Helpers.cpp`. Find out why before you
  change anything. A contract test changes only with my OK, so if it
  pinned something the merged data changed, tell me what and why.
- Make every test pass. Undo must reach the game: add a kind to the debug
  fight screen's `Asked` for taking back, as the table builder's note in
  `evidence\ch17\pilot\takeback.patch` sets out, and carry it out in a
  fight on its own. In a run, the fight itself refuses, so the table shows
  the rules' reason and Ctrl+Z does nothing.
- Open the practice fights from the title: the debug fight and its offer
  of enemies, decks and finds, which keep their take-backs.
- One palette for every screen: move the table's `Palette.h` into
  `src/screen`, and give the run's screens its colors instead of their own.
- In a run, the table's last button and its hint say Continue, since the
  run goes on. A practice fight keeps New Fight.
- Escape with a pile open closes the pile, not the game, and the debug
  drawing the table left unused can go.
- The run's fights use the card table now, with the debug fight log over
  it: make sure the log and the dev screen work there.
- The boss is The Unlit, with its "The", wherever its name stands alone,
  and the sentences that put "The" before a name mustn't double it.
- On the reward screen, say why skipping can be right: there's no limit
  to a deck, but a smaller deck draws its best cards more often.
- Give the runner a command that replays a run's save and prints its
  hash, as it does a fight's record.

Run `.\check.ps1` before you finish, and tell me what you built, what you
chose and anything you'd like decided.
