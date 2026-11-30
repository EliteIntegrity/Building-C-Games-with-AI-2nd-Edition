# The Contract Writer's Second Report, Chapter 31

30 November 2026, 02:03. The same contract writer, resumed with `contract-followup-1.md`. The harness's counters for this pass: 43 tool uses and 1,106,691 ms, about 18 minutes; its token figure, 532,596, is the whole session's. A minute later it sent a second, short message, about wait loops of its own closing, which follows the first. What it said, word for word:

---

I've done all three follow-ups, and every check passes on all four presets, the web's included, with the stand-ins in. The only test cases that fail are Chapter 31's own 17, waiting for the builder's code, as they should. Nothing is committed.

**What I changed**
1. **Chapter 26's order test:** its `runOrder()` in `tests/contracts/Chapter26RunTests.cpp` now lists each PackCard after the TakeCards, by place in the offer. It passes with the stand-ins, and with my throwaway code in, as Chapter 31's order needs. That's the only earlier contract test I touched.
2. **The show marks a supply in a fight's hand:** a supply's line in the hand ends with a space, "Supply" and a full stop, as in "0  Lamp Oil: 1 Stamina, Skill, Used up. Gain 3 Light. Used up. Supply." No other card's line says it. "The Supplies" in `docs/WORDS.md` says so. The show's case now plays on to the next fight after packing, and checks the supply's line and that only one line is marked.
3. **A card packed plays the card-taken cue:** a CardPacked plays `RunCardGained`, with no new sound. `src/sound/Cues.h` now says "CardGained, and from Chapter 31 CardPacked" beside that cue, and `docs/WORDS.md` says it too. A new case checks the cue for a made-up event and for one a real pack makes.

I rewrote the hash list for these, and `docs/HANDOFF.md` is up to date. I acted on your OKs as your message gave them.

**How the new cases were proved:** I put the throwaway code back in, and every test passed, 945 of 945, with the book's tests as before. Then I planted a mistake for each new check, and each failed its case:

| Mistake planted | Case that failed |
|---|---|
| A second card in the show's hand marked | the show's case: two marks |
| No mark on the supply in the show | the show's case: the supply's line wasn't found |
| CardPacked playing no cue | the cue's case |
| CardPacked playing the find's cue | the cue's case |
| The packs listed before the takes | Chapter 26's order test |

The throwaway is out again, and only the stand-ins are left.

**The loop in `AGENTS.md`, all four presets, with the stand-ins in**

| Preset | Built | Checks but the two test programs | Took |
|---|---|---|---|
| windows-debug | yes | 14 of 14 passed | 82 s |
| windows-release | yes | 14 of 14 passed | 67 s |
| windows-asan | yes | 14 of 14 passed | 94 s |
| web | yes, no warnings | 18 of 18 passed | 219 s |

- **`tests.exe`:** 945 cases, 17 failing. They're exactly Chapter 31's: the 16 from my first report and the new cue case. They fail because the stand-ins don't pack, give a fight no supplies, have no words, don't mark, show nothing and play no cue for a card packed.
- **Chapter 31's golden-records case** passes, as it should, since nothing that was there has changed.
- **Chapter 26's order test** passes.
- **`book_tests.exe`:** 197 of 197 pass. Its 18 failed assertions are in the book's marked cases, the same count as with the throwaway in.

The web build was the one -Wswitch could have broken, and the stand-ins' switch cases hold it. The whole loop took 588 seconds, and this follow-up took about 18 minutes in all, at 8 processors.

I have no questions.

---

Its second message, word for word:

Those two notifications are only my leftover wait loops closing after the four-preset run finished. Nothing new has run since, so my last report still stands: all four presets build and pass their checks, and only Chapter 31's 17 cases fail, waiting for the builder's code.
