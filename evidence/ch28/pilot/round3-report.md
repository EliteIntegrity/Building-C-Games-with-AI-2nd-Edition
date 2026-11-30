# The Round 3 Inspector's Report, Chapter 28

28 November 2026. A fresh instance, from `round3-brief.md`, wrote `docs/balance/round-3.md` in the game, which is kept here too as `round3/round-3.md`. The harness's counters: 197 tool uses, about 76 minutes and 406,392 tokens. What it said, word for word:

---

I've written `docs/balance/round-3.md`, and it's the only thing I wrote in the repository; nothing in C:\Temp changed. The other builder's edits were already in the tree and I didn't touch them. No sound or window was used, nothing was downloaded, at most 12 runners ran at once at Low priority, and the work took about 75 minutes.

## What made the four runs endless

**It's the bot, not the game.** In all four, the Light was at 10, the draw pile was empty and the discard pile held only the other Trim the Wick. Two Limelights had been played and used up, which is how the draw pile emptied. Playing Trim the Wick gains no Light at 10, shuffles in the discard pile and draws the other Trim, so the fight is exactly as it was. The bot's "for a draw" part counts any card in the draw and discard piles as something to draw, so it played the same card 993 to 996 times. A person would just end the turn, which is always allowed.

- **Shortest record:** 13 lines, from seed 18190, using the dev command `give limelight` twice. It's printed in the document. After its 12th line, `runner show` offers only `end` and `play 8`. After the 13th, and after any number of further `play 8`, the show is word for word the same.
- **The fix (a bot change, so yours, in `docs/BOT.md`):** "There's a card to draw while the draw pile holds at least one card, or the discard pile holds one that doesn't draw." I built a runner from a temp copy of the `bd5f750` source with only that change.
  - The four seeds now finish: 9238 won, the other three lost on level 13.
  - The 20,000-seed base batch is identical to the job's, hash for hash.
  - Limelight can now be judged: `worse`, 5,226 never taken against 5,088 always taken, 351 seeds to 213.
- **A separate game question:** a card that costs 0 and draws 2, played with a 0-cost attack once the draw pile is empty, repeats for free. A 41-line record with two Trim the Wick+ and a Point Chisel kills three Dust Beetles in turn 1 without spending its last Stamina. This is where John's "Point Chisel+ costs nothing" matters. It ends fights rather than making them endless, so the batches can't find it. The design question is whether a 0-cost card may draw more than one.

## What I checked

Every check `docs/LONGJOB.md` lists, redone from the files, came back clean apart from the four endless runs. All 95 verdicts, recounted seed by seed, match the job's `judgments` files and `results.txt`. I also recounted with the runner itself:
- `runner numbers` on copies of `base`, `take-limelight` and `take-crowbar` gave a byte-identical `numbers.txt` each time.
- 12 records replayed to their hashes with `runner run`.
- 110 seeds played again with `runner batch` gave the same lines.

The job's runner and data match the Release build and `data/` at `bd5f750`. The data is unchanged since Round 2, so everything that moved between the two long jobs moved with the bot.

## Verdicts

| Target | Round 3 | Met? |
|---|---|---|
| Wins | 5,226 of 20,000, 26.1% (Round 2: 21.5%) | yes |
| Losses in the last third | 88.0% | yes |
| No card in nearly every winning deck | Heavy Hammer highest, 42.6% | yes |
| No card better left untaken | 36 cards `worse`, plus Limelight `worse` once fixed | no |

**What moved since Round 2:** Heavy Hammer, Sledgehammer and Follow Through went from worse to `same`, and Lantern Swing and Gaff Hook to `better`. Seven cards became `worse`, mostly because the better bot raises the bar. Feel the Way improved from z −14 to −3.2. Lights Out got worse, from −11.3 to −20.5. Among the finds, Spare Wick is now the only one worse than none.

**Which verdicts judge the bot:**
- **Six by the contract's own test** (the bot holds them): Douse, Burn the Oil, Magnesium Flash, Night Work, Snuff the Wick and Embrace the Dark. The other 30 pass that test, but most are still judged by three things the bot can't weigh.
- **Boss triggers:** the Last Lamplighter gains Might at Light 8 or more, and the Unlit Devours in the Dark. Naming the boss in each run only one batch won shows Spare Wick loses at the Lamplighter only (401 seeds to 41) and Lights Out mostly at the Unlit (651 to 107).
- **Cards that hit every enemy** are weighed on one enemy (Splinter most of all).
- **Exposed applied ahead, and Gear perks**, aren't counted: Crowbar, Ear Trumpet, Padded Harness, Night Eyes and Smoked Goggles.
- **The Light cards themselves** (Lamp Oil, Flare, Light the Way, Limelight, By Lamplight) mostly sit in the hand, because 80% of fights end in the Bright. That's a question about the lamp's pace, not the bot.

**John's Mimic:** its Slam of 11 is by far the biggest single blow in the upper caves; the next biggest is the Pale Crawler's 6.

## Proposals

All are over the same 20,000 seeds, tried on copies only:

| # | Change | As it is | With the change |
|---|---|---|---|
| 1 | The bot's draw fix (bot) | 4 runs endless | none, every other run identical |
| 2 | Rock Mimic's Slam 11 → 8 | 5,226 won | 5,282, `better`; upper-cave fights cost 28% less health |
| 3 | Shore Up 11 → 15 Guard | `worse`, z −6.8 | `same` |
| 4 | Double Jack 6×2 → 7×2 | `worse`, z −3.5 | `same` (8×2 overshoots to `better`) |
| 5 | Feather and Wedge 5 → 6 Bleed | `worse`, z −4.4 | `same` |
| 6 | Boulder Wall 15 → 20 Guard | `worse`, z −2.3 | `same` |
| 7 | Chisel Strike 3 → 4 damage | `worse`, z −2.2 | `same` |
| 8 | Clove Hitch 5 → 6 Guard | `worse`, z −2.8 | `better`, z 2.5 (the smallest step) |
| 9 | Aimed Blow 10 → 11 | `worse`, z −2.2 | `same` |
| 10 | Open the Seam 12 → 15 Bleed | `worse`, z −2.7 | `same` |

Mended forms are raised where needed so each stays better than its plain card. With 2 to 10 together, the bot wins 5,475 (27.4%) and every target is still met; John's seed is still won.

- **Waiting for a second player:** Crowbar at 6 and Splinter at 4 damage with 3 Bleed both clear the line in their trials, but their worth is partly what the bot can't count.
- **Not proposed:** Unseen Hooks at 5 Bleed was still `worse`. No step tried for Handful of Hooks lands at `same`: as it is it's `worse`, and one more hook or one more Bleed is far `better`.
- **Point Chisel:** no change. It's `better` when taken (z 9.2) and in 11.9% of won decks.

My trial copies, built runner and batches are in `%TEMP%\wickdown-round3`, which is large: about 75 batches of 20,000 records each. My scripts are in the session scratchpad.

Files are in C:\LCPPBBG\WITH AI\pilot\docs\balance:
- round-3.md
