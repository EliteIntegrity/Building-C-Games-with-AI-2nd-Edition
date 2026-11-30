# The Reviewer's Report on the Contract, Chapter 31

30 November 2026, 03:25. The fresh reviewer, from `review-brief.md`, on the contract, `08f18d5`, read while the builder worked. It finished long before the builder, but the lead's two agents were started together and their reports reached the lead together. The harness's counters: 52 tool uses, 640,868 ms (about 11 minutes) and 225,433 tokens. What it said, word for word:

---

I found no break of the design or of a rule in `AGENTS.md`. What I did find are cases that let real mistakes through, and one wrong premise in the builder's brief. I changed nothing, and my only trial files are in `<scratchpad>\ch31\review`. One thing to own up to: `contract-verdicts.md` sits in the same folder as the reports, and I read it before I saw that my brief said I wasn't to have it. I kept my own read.

## Findings

**1. A builder who takes played supplies out of the pack by card id, not by card number, passes every case. This matters most.**
- **What's wrong:** `Run.h` (lines 179–185) says a supply was played when a Played event has its card number. Two mistakes would pass anyway:
  - removing a pack card whenever a card with its id was played or used up;
  - removing every copy of that id from the pack at once.
- **Where:** in `Chapter31FightTests.cpp`, the cases at lines 145–192 and 194–253; every Chapter 31 case that ends a fight with a pack.
- **How I know:** by reading, not by a build. In every one of those cases the deck is the starting deck, with no copy of a supply's card, and the pack never holds two of one card. The bot's run in `Chapter31TellTests.cpp` stops as its next fight starts, so no fight ends there. So the right rule and both wrong ones give the same pack in every case.
- **How much:** the design's "One that wasn't goes back in the pack" breaks in real play. Taking Lamp Oil into the deck and packing another happens in the game, and so does packing Lamp Oil twice. Playing the deck's copy would quietly cost the caver the supply, or both copies.
- **What I'd do:** add two cases to the contract:
  - a pack of Lamp Oil and Lamp Oil with one played: the pack keeps one;
  - a deck holding Lamp Oil and a pack of Lamp Oil, where only the deck's copy is played: the pack keeps it.

**2. The builder's brief asks a question with no answer: Chapter 16's soak never packs.**
- **What's wrong:** the soak's `candidates()` in `Chapter16SoakTests.cpp` (lines 17–59) builds its own list of choices and never includes `Choice::packCard`. Its runs can never pack, so its fights never have supplies.
- **How I know:** by reading, and I ran the soak on the stand-in build: it passes and never touches the pack.
- **How much:** the builder's "how many of its runs pack a card" will come back as none. More to the point, nothing plays supplies at random and checks that runs end and replay to their hash. Chapter 16's soak is a contract file, so the builder can't close this gap.
- **What I'd do:** either add a Chapter 31 soak to the contract, with packing in its choices and checks on the pack, or drop that question from the brief.

**3. "Won or lost" holds only for a win.**
- **What's wrong:** no case loses a fight after playing a supply (`Run.h`, line 179). A builder who updates the pack only when a fight is won passes.
- **How much:** low. The run is over, so the player sees it only where the show prints the pack after the loss, but the final state and hash differ from the contract.
- **What I'd do:** one case: play a supply, lose the fight, and check the pack.

**4. Smaller things the cases don't hold.** All low, since the natural way to build each one gets it right:
- No case packs from a discovery's journal page, which the design names.
- No case plays a supply that needs a target. Open the Seam is the real data's only one.
- No fight with supplies shuffles, because both test setups keep the deck's order. So no case holds that the supplies come in after the Shuffled event; a builder could add them before it.
- No case ends a turn with a Kept card, such as Chalk the Wall, beside a supply, so "in their order" isn't held.

**5. Out of date.** `docs/HANDOFF.md` line 65 still calls the contract uncommitted, but it's commit `08f18d5`. Trivial.

## What I checked and found sound

- **The golden hash list:** I cut both golden runs after every choice and ran each cut through `pilot`'s runner from `aa22c95`. All 64 hashes match `Chapter31Steps.txt`. Every record's last hash in it matches its `.hash` file, and the golden case passes on the `08f18d5` build.
- **The stand-in build:** in `Chapter31Tests.cpp` and `Chapter31FightTests.cpp`, 10 of 11 cases fail as they should and the golden case passes. Chapter 26's order case and Chapter 16's soak pass.
- **The bot:** its checks against an offer it could pack from pass with the real bot, which never picks a pack. Its rules choose by kind, and its fallback is the first Choice, Skip.
- **The new kinds:** `PackCard` and `CardPacked` go at the ends of their lists, so every earlier number and the golden records stay as they were.
- **The trader:** its cards are held apart from the offer, so packing can't reach them.
- **One place:** a run makes every fight's setup in one spot (`RunSteps.cpp`, line 148), so hard fights and the boss get the supplies too.
- **Saves:** a supplies save read by `pilot` is refused cleanly, with "can't be read, so a new one starts afresh".
- **The standing orders:** no changed file runs past 500 lines, and no code line past 80 columns. `TakeBack.h` and every new test file are in the hash list. The new helpers have their comments.
- **Against the design:** the headers, `docs/BOT.md`, `docs/WORDS.md` and the Chapter 26 change all match "Supplies".

## What I'll try on the builder's work

1. A small test program of my own, in my trial folder, for the cases in findings 1, 3 and 4.
2. A soak of my own with packing in its choices, over 60 or more seeds, checking that each run ends, replays to its hash, keeps a pack of two at most, holds only Used-up cards, and starts each fight with the pack as its supplies.
3. The 64 golden run hashes again with the merged runner, plus the golden case and the golden batch.
4. The card table's mark with a card the dev screen gave beside a supply, and the reward screen with five cards on the real canvas.
5. A record that packs, through the runner's `run` and `show`.

**Question:** do you want findings 1 and 2 put into the contract before the builder's work lands, or should I test them against the builder's code in the follow-up? I'd add the cases now, since a builder's code can only be held to them once they're in the contract.
