# The Contract Writer's Answer to the Follow-Up, Chapter 11

19 November 2026. The same instance, after `contract-followup-1.md`. The harness's counters for the follow-up: 41 tool uses, and about 10 minutes. The session came to 912,043 tokens in all. What it said, word for word:

---

I've made the Glowstone change, and nothing else. It isn't committed. The code still compiles cleanly, and I rebuilt the throwaway implementation in a scratch copy to prove it, then deleted the copy. All 230 test cases pass there, along with the book's tests, the include check and the runner check.

**The rule**
- `src/rules/Trigger.h`: `LightFell` is now at the end of `Moment`, after `PlaceEntered`.
- `src/rules/Fight.h`: the list of moments now says LightFell comes just after the LightChanged moment, once LightChanged's triggers have acted, and only when the Light fell. A rise has no LightFell. A change that can't happen makes neither moment.
- `data/finds.json`: the Glowstone's trigger is now at `light_fell`, still 5 Guard when the Light is 3.
- `docs/DATA.md`: `light_fell` joins a trigger's moment words, last as in the rules, and the matching problem's words. One sentence says when it comes, with the Glowstone as the example.

**The tests you asked for**, in the Glowstone test:
- Trim the Wick from 2 to 3 doesn't wake it.
- The lamp burning from 4 to 3 does, and so does Snuff taking it from 5 to 3.
- I added one check on the order: the Flicker Charm's LightChanged Guard comes first, then the Glowstone's, even though the Glowstone is listed first.

**Tests the new rule forced**
- **Spare Wick with the Glowstone:** Spare Wick lifting the Light from 1 to 3 is a rise, so the Glowstone stays quiet and the Crawler's Bite now deals its full 6.
- **A moment inside a moment:** this test used the Echo Shell raising the Light to 3. It now uses Trim the Wick raising the Light to 4, with the Down Charm dropping it back to 3 inside that change, which wakes the Glowstone.
- **Loader tests:** `light_fell` loads as a moment, and the moment problem's words in three places gain it. The Glowstone's expected trigger text is updated, and so is the test helpers' word list that writes it.

I also broke the rule three ways in the throwaway: LightFell on a rise too, LightFell before LightChanged's triggers, and no LightFell at all. The tests caught each one.
