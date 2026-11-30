# The Lead Instance's Second Report, Chapter 31

30 November 2026. From the lead instance, resumed with `lead-followup-1.md` to settle Codex's three findings on `supplies`, which it did with one builder and no reviewer. Everything it gave and got back is in `lead\codex`, word for word. The lead checked its work. Its commits touch only `supplies` and change tests and documents alone, the contract check passes with 196 files, and `pilot` and the other copies are as they were. On the third finding, the lead agreed with it: the "Until the builder writes them" paragraphs in contract documents read as history, so they stay. The lead told the builder fixing Codex's findings on `pilot` to keep `docs/SHIP.md`'s paragraph of the same kind for the same reason. The harness's counters for this round: 46 tool uses, about 62 minutes and 456,157 tokens. What it said, word for word:

---

I settled Codex's three findings on my branch: I fixed the first one and left the other two as they were. `.\check.ps1` passed on `supplies` at `446d825`, with two processors, from 08:03 to 08:33. That covered all four presets and the browser check. I didn't touch `pilot`, `pilot-polish` or `wickstand`.

## What I decided, and why
1. **The browser check never packs a supply (should fix): yes, with one part done another way.** It was the one path no check walked: a Pack click on a real page that reaches storage, survives a reload and replays.
   - **What it does now:** the browser check loads a bot's save that stops just before an offer with a Used-up card. It clicks Pack, reloads, goes down to the next fight and plays the supply. Then the runner replays the save to the hash the page's console printed.
   - **Not done as asked:** I left the discovery's offer out of the browser. It is the same reward screen, which the game picks from the run's state, so only the rules' way into it differs. A new test packs a card offered on a journal page instead.
2. **A crowded hand can hide a supply's "Supply" mark (could fix): no.** By Codex's own measure the mark stays whole up to 16 cards. At 17 only part of its last letter goes under the next card. A hand that size needs a dozen cards beyond the turn's five, and lifting the card shows the mark whole. Moving it would mean changing the card table's layout for a case few runs ever reach.
3. **The paragraph in `docs/WORDS.md` that still calls the words stubs (could fix): no, as before.**
   - Its sentence begins "Until the builder writes them", so it still reads true as history.
   - It is written exactly like Chapter 28's paragraph just above it.
   - Chapter 30's seams kept the same kind of sentence in `docs/SHIP.md`.
   - Codex asks the same of `docs/SHIP.md` in its pilot finding 12. If you decide there that contract documents get updated after their builds, this paragraph should follow, and I'd change it the same way.

## What my agent did
I resumed the same builder, since it already knew the browser check, and gave it two processors with one job at a time.
- **The browser check, in a new file `tests/BrowserSupply.mjs`:** seed 1's first offer wouldn't do, because only a discovery lies below it. The check uses seed 1's offer after 50 choices instead: Open the Seam, which needs a target, so the page's aiming gets tried too.
- **The journal-page test, `tests/engine/SupplyOfferTests.cpp`:** it packs a card offered on seed 18's journal page and replays the saved record.
- **Seen failing first:** the browser check failed with the Pack click planted 30 units off its button. That was on its first version, before it switched offers. The click code didn't change after that, so I accepted it. The journal-page test failed with a planted rule that refuses packing at a discovery.

I read the diff, which touched only tests and documents. I didn't brief a reviewer this round, because the change is a check and a test, and I read both myself.

## Commits on `supplies`
- `6837893`: the builder's work, merged as `c2ba45c`
- `446d825`: my handover

## The check
In the final run, the new part of the browser check said: "at seed 1's offer, after 50 choices, Pack packed Open the Seam: pack 0". It then went down to a fight and played Open the Seam from the hand. The runner replayed its 58 lines to `81315262d6ddbfaf`, as the console said, with Open the Seam used up.

## Time and tokens
| Who | Time | Tool uses | Tokens |
|---|---|---|---|
| Me | 07:32 to 08:35, about an hour | not reported | not reported to me |
| Builder | about 27 minutes | 63 | harness figure went from 479,777 to 553,320, a running total for its session |

No other agents ran.

Everything is in `C:\LCPPBBG\WITH AI\evidence\ch31\pilot\lead\codex`, word for word: your message, a copy of Codex's report, my follow-up to the builder, its report, and my verdicts on each finding.
