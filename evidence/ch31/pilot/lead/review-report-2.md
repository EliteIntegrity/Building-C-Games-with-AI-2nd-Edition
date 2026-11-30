# The Reviewer's Report on the Build, Chapter 31

30 November 2026, 03:30. The same reviewer, resumed with `review-followup-1.md`, on the builder's work merged into `supplies` as `7e7685d`. It sent its report to the lead as a message as it finished, and then handed back a shorter version of it as its final word, so both follow. The harness's counters for this pass: 21 tool uses and 244,436 ms, about 4 minutes; its token figure, 272,942, is the whole session's. What it said, word for word:

---

Chapter 31, second review: the builder's code passed every one of my trials, and I found one gap, in its soak.

I tried findings 1, 3 and 4 against the builder's code with a program of my own, `supply_trial.cpp` in my trial folder `<scratchpad>\ch31\review\trial`. I built it there against the Debug libraries in `pilot-supplies-pack` and ran it on the real data. All 22 of its checks pass, and each run it plays replays from its record to the same hash and description:

- **Two Lamp Oils packed, one played:** one Lamp Oil stays in the pack.
- **A Lamp Oil in the deck and one in the pack, only the deck's played (number 0):** the pack keeps its Lamp Oil.
- **Lamp Oil played, then the fight lost:** the phase is Lost and the pack is Flare alone.
- **Open the Seam as a supply:** refused with no target, played at enemy 0, used up, and gone from the pack afterwards.
- **Chalk the Wall beside two supplies at the turn's end:** the hand keeps Lamp Oil, Flare, Chalk the Wall, in that order.
- **A fight that shuffles:** its events start FightStarted, Shuffled, CardAdded.
- **A journal page, seed 18:** it offered Rock Sack, Heavy Hammer and Eyes Adjust. Packing Eyes Adjust was allowed, and the pack then held it.

Two more runs on the builder's own build:
- Its `tests.exe` passes 20 of 20 cases: Chapter 31's rules cases, both soaks and Chapter 26's run tests.
- I cut the two golden runs after every choice and ran each cut through the merged runner. All 64 hashes match `Chapter31Steps.txt`.

**Finding 1: the builder's soak doesn't check what a fight leaves in the pack.** This is the one real gap.
- **Where:** `tests/engine/SupplySoakTests.cpp`.
  - Lines 136–156 check the pack's size, that every card in it is Used up, and each fight's supply numbers as it starts.
  - Lines 160–165 check that the run replays to its hash.
  - Nothing compares the pack after a fight with the supplies that fight played.
- **How I know:** by reading. A build whose played supplies never leave the pack, or leave by id, still keeps the pack to two Used-up cards and replays the same, so it passes. The contract's cases catch "never leave" but not "by id" (my first finding on the contract). The soak is the one test whose random runs could meet a deck copy beside a supply, or two of one card in the pack, and it doesn't check what's left of the pack after them.
- **How much:** low to medium. My trial shows the code is right today; this is about guarding later changes.
- **What I'd do:** when a fight ends, check the pack against the pack at the fight's start, less each supply whose number has a Played event, in order. When a fight starts, check that the supplies' card ids in the hand match the pack's, in order.
- **On the builder's first question:** I'd make this twin soak stronger rather than change Chapter 16's contract soak to match it.

**Finding 2: one stale line.** `docs/HANDOFF.md` line 64 says "Chapter 31's build, uncommitted", but it's committed as `c2a4a3a` and merged as `7e7685d`. Trivial. The stand-in sentence the builder flagged in `docs/WORDS.md` (line 89) follows Chapter 28's paragraph at line 87, which was left as written, so it's your call whether it counts as history.

**What I read and found sound:**
- **The rules:**
  - A played supply leaves the pack by its card number, through `unplayed()` in `RunSteps.cpp`, before the win/loss split, so a lost fight is covered.
  - The supplies come in after the shuffle, with the supply numbers taken before each card is added.
  - At a turn's end, one pass keeps Kept cards and supplies in their order.
  - `packable()` checks room in the pack and that the card is Used up.
  - The record line is `pack N`.
  - The pack and the supplies are described only when there are some, so the golden runs hash as before.
- **The card table** marks a supply by its number in the View's supplies.
- **The reward screen's Pack buttons** come from `canApply(packCard)`.
- **The show** words each pack choice through the words part.
- **The two pictures:**
  - On the reward screen, Pack sits under Catch Your Breath only, the pack's line is in its frame, and Take None is on the right.
  - On the card table, the Supply tag is on the supply Lamp Oil and not on the deck's Lamp Oil beside it.

**Not tried:** the reward screen with five cards on the real canvas. Only the builder's `PackScreenTests.cpp` covers it, and I didn't run its screen tests.

I changed nothing in either copy, and built and ran nothing in `pilot-supplies`.

---

Its final word, as it handed back, word for word:

The builder's code passed every trial I ran. That covers the three findings from my contract review: played supplies leaving the pack by card id, a fight lost after playing a supply, and the smaller cases. The one real gap is in the builder's own soak test. I sent this report to the lead as well.

**How I tried it:** I wrote my own program, `supply_trial.cpp`, built it in my trial folder against the builder's Debug libraries, and ran it on the real data. All 22 of its checks pass, and every run it plays replays from its record to the same hash:

- **Two Lamp Oils packed, one played:** one Lamp Oil stays in the pack.
- **A Lamp Oil in the deck and one in the pack, only the deck's played:** the pack keeps its Lamp Oil.
- **Lamp Oil played, then the fight lost:** the run is lost and the pack holds Flare alone.
- **Open the Seam as a supply:** refused with no target, then played at an enemy, used up, and gone from the pack.
- **Chalk the Wall beside two supplies at the turn's end:** the hand keeps all three, in order.
- **A fight that shuffles:** the supplies come into the hand after the shuffle.
- **A journal page (seed 18):** a Used-up card offered there could be packed, and was.

Two more checks on the builder's build:
- Its `tests.exe` passes all 20 cases I ran: Chapter 31's rules cases, both soaks and Chapter 26's run tests.
- The merged runner reproduces all 64 golden run hashes, cut after every choice.

**Finding 1, the soak (low to medium):** `tests/engine/SupplySoakTests.cpp` never checks what a fight leaves in the pack.
- Lines 136–156 check the pack's size, that its cards are Used up, and the supplies' numbers as a fight starts. Lines 160–165 check replay.
- A build whose played supplies never left the pack, or left by card id, would still pass. The soak is the one test whose random runs meet a deck copy beside a supply, or two of one card in the pack.
- The code is right today, so this only guards later changes. I'd add a check at each fight's end that the pack equals the starting pack less the supplies played, in order.
- On the builder's question about Chapter 16's soak: I'd strengthen this soak rather than change Chapter 16's contract test to match it.

**Finding 2 (trivial):** `docs/HANDOFF.md` line 64 still says the build is uncommitted, but it's committed as `c2a4a3a` and merged as `7e7685d`. The stand-in sentence the builder flagged in `docs/WORDS.md` (line 89) matches how Chapter 28's paragraph was left, so it's the lead's call whether it counts as history.

**Read and sound:**
- **The rules:** played supplies leave the pack by card number, and on a loss too. Supplies come in after the shuffle. At a turn's end, Kept cards and supplies stay in order. Packing checks for room and a Used-up card. A run with an empty pack is described and hashed as before.
- **The screens:** the card table marks a supply by its number in the fight's View. The reward screen's Pack buttons appear only where packing is allowed.
- **The two pictures:** Pack sits only under the Used-up card, and the Supply tag is on the supply but not on the deck's Lamp Oil beside it.

**Not tried:** the reward screen with five cards on the real canvas. Only the builder's own screen tests cover it, and I didn't run them.

I changed nothing in either copy, and built and ran nothing in `pilot-supplies`.

Files are in `<scratchpad>\ch31\review\trial`:
- supply_trial.cpp
- build.ps1
