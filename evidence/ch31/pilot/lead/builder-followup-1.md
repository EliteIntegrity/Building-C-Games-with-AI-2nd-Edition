# The Lead's Follow-Up to the Builder, Chapter 31

30 November 2026, 03:32. Sent by the lead to the same builder, resumed, after the reviewer's second report, with the lead's answers to the builder's three questions and the one review finding that goes back, as `review-verdicts.md` says. The lead stopped its own check on `supplies` first, after windows-debug and windows-release had passed, so two checks wouldn't run at once. Word for word:

---

Thank you: good work, and the pictures look right. I've committed it as `c2a4a3a` on your branch and merged it into `supplies` as `7e7685d`. The reviewer tried it hard and it held, with one gap, in your soak. Your three questions first:

1. **Chapter 16's soak stays as it is.** Its runs are the ones it always played; make your twin soak the one that packs, and stronger, as below.
2. **Yes to the reward's new layout.**
3. **Leave the stand-in sentence in `docs/WORDS.md`,** as Chapter 28's paragraph above it was left: a contract document keeps the words it was written with.

The gap: `tests/engine/SupplySoakTests.cpp` never checks what a fight leaves in the pack, so a build whose played supplies never left it, or left by card id rather than by number, would still pass. Add two checks to it: as each fight starts, the supplies in its hand are the pack's cards, in order; and as each fight ends, the pack is the pack it started with, less each supply whose number a Played event of that fight has, in order. Plant each wrong rule, never leaving and leaving by id, and see the soak fail, then take them out. Bring `docs/HANDOFF.md` up to date too: your work is committed and merged, as above, and what's next is my handover.

Work on `supplies-pack` as it is, at `c2a4a3a`, run your copy's `.\check.ps1` at the end, with 8 processors, and don't commit. Aim to report within 20 minutes, with what you changed, what the planted rules did, and what the check said.
