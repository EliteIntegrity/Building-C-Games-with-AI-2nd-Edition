# The Builder's Answer to Follow-Up 2, Chapter 27

27 November 2026. The same builder's answer to the lead's second follow-up, making Round 2's decisions. The harness's counters for the follow-up: 15 tool uses and about 21 minutes; its token count, 607,429, is the whole session's. What it said, word for word:

---

All four data changes are made, the targets still hold, but only one of the three cards ended where its trial said: Lantern Swing and Gaff Hook are `worse` again. `.\check.ps1` passed: debug, release and AddressSanitizer passed all 15 each, the web passed all 20, and the browser check passed in Edge. Nothing is staged or committed.

**The data changes (first commit):** in `data/cards.json`, Lantern Swing deals 5, Single Jack deals 4 twice, Gaff Hook deals 12 (its Bleed stays 3), and the mended Heavy Hammer deals 18. No test pinned the old numbers, so no test changed. With them go the new section in `docs/balance/round-2.md`, an entry in `docs/DECISIONS.md`, and `docs/HANDOFF.md` brought up to date.

**The golden files (second commit):**
- `tests/records/run-22.txt` has the new data fingerprint; its hash is the same as before.
- `tests/batches/seeds-1-10.txt` is made again: five of its lines changed, and it still wins 3 of 10.
- The browser's run, recorded again with `CheckBrowser.mjs`: `tests/records/browser-2729815280.txt` and `.hash` are deleted, and `browser-2084795085.txt` and `.hash` are new.

The fight records and the book's record don't use the data's fingerprint, and they replay to the same hashes.

**The numbers, measured again with the game's own data:**
- **Base batch, 10,000 seeds:** 2,118 won (21.2%), exactly as the trial of the three together said. 7,070 of the 7,882 losses came on levels 9 to 13, 5,271 of them at the boss, and no run was stopped. All three targets are met.
- **Single Jack, 2,000 seeds:** `same` (never 426, always 410; 62 seeds to 46), as its trial said.
- **Lantern Swing, 10,000 seeds:** `worse` (never 2,139, always 2,070; 263 to 194). Its trial said `same`.
- **Gaff Hook, 10,000 seeds:** `worse`, just over the line (never 2,122, always 2,077; 265 to 220). Its trial said `same`.
- **John's seed:** the bot still wins it, on level 13.

Lantern Swing and Gaff Hook moved back because each trial changed its card alone. With all three cards stronger, never taking one still leaves the bot the other two, so its never batch won more. I've written this up in `round-2.md` and proposed nothing.

One thing for you to decide: three mended forms are now no better than their plain cards. Single Jack+ deals 4 twice, the same as Single Jack. Gaff Hook+ deals 11 and 4 Bleed, less damage than Gaff Hook's 12. Lantern Swing+ deals 5 with 2 Light, against the plain card's 5 with 1.

I've deleted `%TEMP%\wickdown-trial`.
