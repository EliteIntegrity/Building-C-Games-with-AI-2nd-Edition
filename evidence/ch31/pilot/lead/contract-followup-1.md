# The Lead's Follow-Up to the Contract Writer, Chapter 31

30 November 2026, 01:52. Sent by the lead to the same contract writer, resumed, after reading its report and the contract's diff, with the lead's answers to its three questions, as `contract-verdicts.md` says. Word for word:

---

Thank you: the contract reads well, and I've checked its headers, documents and cases against my design. Your answers:

1. **Yes to `runOrder()`.** In `tests/contracts/Chapter26RunTests.cpp`, let it list each PackCard after the TakeCards, by place in the offer, as `Run.h` now gives them, and rewrite its hash. That's my OK to change an earlier contract test, and only that one.
2. **Yes, the runner's show marks a supply in a fight's hand,** with `words::SUPPLY`, as the card table does. Say how in `docs/WORDS.md`, and add it to the show's case, with a planted mistake to prove it.
3. **Yes, a card packed plays the cue a card taken plays,** with no new sound. If `src/sound/Cues.h` names what plays each cue, add CardPacked there, which is my OK to change that line. Prove it in a case the same way.

Then build the web preset too, since -Wswitch is the web's, and run its checks but the two test programs, as you did the Windows presets'. Run the loop in `AGENTS.md` again on all four, with the stand-ins in, and tell me which cases fail and why, and the time you took. Change nothing else, keep to 8 processors, and don't commit. Put any question in your report as you end your turn.
