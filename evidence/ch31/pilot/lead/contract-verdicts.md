# The Lead's Verdicts on the Contract, Chapter 31

30 November 2026. On `contract-report.md`, the contract writer's first report, and the contract as it stood uncommitted in `C:\LCPPBBG\WITH AI\pilot-supplies`. The lead read the diff of every shared header the contract changed (`Run.h`, `RunView.h`, `Fight.h`, `View.h`, `Choice.h`, `Event.h`, `Record.h` and `Words.h`), `docs/BOT.md` and `docs/WORDS.md`, the stand-ins in `Fight.cpp`, `Record.cpp`, `Describe.cpp`, `EventText.cpp` and `Timings.h`, the list of the 17 new cases, and two of them in full, the golden records hashed after every choice and the run that packs, saved and loaded, since those hold the design's central promise.

## What Holds

The contract is the design, said precisely. The pack is in the run's setup, state and View, with `PACK_SIZE` in `RunView.h`; packing is `pack 1`, listed after the takes, and draws no number; a fight's supplies come into the hand after the shuffle and before the FightStart moment, numbered as added cards are, and stay as Kept cards do; and a supply that was played leaves the pack as the fight ends. Every promise of "nothing that was there changes" is in a comment of the header that makes it, and the strongest is a test: 198 hashes, after every choice of the six golden records, taken from the code at `aa22c95` before anything changed, which every build must match. That's the test the first build's lead wished it had written, since there its contract compared only a run's last hash and missed a change at a reward. The saved-and-loaded case cuts a run that packs two supplies, plays one and keeps the other after every choice, and replays each cut to the hash the run had there.

It proved every case with throwaway code and 18 planted mistakes, and it checked that every situation its cases set up can happen in the real game, with a throwaway scan of 60 bot runs, as the brief asked.

## Its Decisions, Where the Brief Left a Choice

- **A supply that isn't Used up is ruled out where a fight's setup is checked.** Agreed. The fight then needs no rule for it, and the run can only pack Used-up cards anyway.
- **No run event when a played supply leaves the pack.** Agreed. The fight's own Played and UsedUp say it, of a card its View marks as a supply, and a find that breaks in a fight leaves the run's finds the same way, with no event of the run's. One rule for both is easier to keep.
- **`TakeBack.h`, split out of `Fight.h`, and `tests/BookTests.cmake`, split out of `tests/CMakeLists.txt`,** each moved word for word to keep a file to 500 lines. Agreed: the length check is a standing order, and a move changes nothing.
- **The map says "Lamp Oil goes in your pack." just after a card is packed,** as it says a card taken joins the deck. Agreed, though my design note says the map shows nothing of the pack. That's the event's words, shown where a card taken's are, not the pack itself, so the note stands as I wrote it, and this verdict says why.
- **The words** are mine, word for word, with the line's joining rules filled in. Agreed.

## Its Question and Its Two Offers

1. **Chapter 26's `runOrder()` must list the packs after the takes. Yes.** My own brief put the packs after the takes, and an earlier contract test, whose runs meet the real Lamp Oil and Flare, lists an offer as Skip and Takes only, so no builder could pass it. Changing the earlier test, with its hash, in the contract's own commit is the honest fix: the order is mine, so the test of it is too. The writer was right to change none of it without asking.
2. **The runner's show marks a supply in a fight's hand. Yes.** The show is a run as a player sees it, and a player sees the mark.
3. **A card packed plays the cue a card taken plays. Yes.** A Pack button that made no sound where Take beside it does would feel broken, and reusing the cue keeps the design's "no new sound".

## What Went Back

One more thing, beyond the answers: the report said the web preset wasn't reached, since `.\check.ps1` stops at the first preset's tests in a contract job. A contract that adds a Choice and an Event must build where -Wswitch is an error, so the follow-up, `contract-followup-1.md`, asks it to build the web preset and run its checks but the two test programs too, as it did the Windows presets'.

## Committed

The second report, `contract-report-2.md`, did all three and built the web preset too: every check but the two test programs passed on all four presets, and only Chapter 31's 17 cases failed, as they should. The lead read the two new diffs, `Cues.h` and Chapter 26's `runOrder()`, saw that `src/` held only stand-ins, ran the contract check and the docs check, and committed the contract, with the design, Chapter 26's changed test and the hash list, as `08f18d5`, "Chapter 31's contract: one-use supplies, a pack of two Used-up cards that come into the hand as each fight starts".