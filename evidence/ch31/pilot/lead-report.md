# The Lead Instance's Report, Chapter 31

30 November 2026. From the lead instance sent `lead-brief.md`, which worked in `C:\LCPPBBG\WITH AI\pilot-supplies`, on `supplies`, from `aa22c95`, from 00:41 to 04:26. It ran a contract writer, a builder and a reviewer of its own, and everything it gave them and got back is in `lead`, word for word. I checked its work when it reported: its six commits touch only `supplies`, the contract files change only in its contract commit, `pilot` and Wickstand are as they were, the contract check passes with 196 files, and `.\check.ps1` passed for me too at `64c4090`. The builder's pictures are in `supplies-pictures`. The harness's counters for the lead's own run: 157 tool uses, about 225 minutes and 398,650 tokens; its agents' counters are in the table below. What it said, word for word:

---

Supplies are built on `supplies` and merged there, and `.\check.ps1` passes at the branch's last commit, `64c4090`. It passed on all four presets and in the browser check, running from 04:00 to 04:24. I took about 3 hours 45 minutes in all, over the three you gave me. `pilot` is untouched by me; its head is now `9da5521`, a commit I didn't make. Nothing was pushed or downloaded.

## What I designed, and why
A supply is a card marked Used up, such as Lamp Oil, Flare or Blasting Charge, carried in the pack instead of the deck.
- **How the caver gets one:** wherever cards are offered (after a fight, or on a discovery's journal page), a Used-up card can be packed instead of taken. It's one choice from the offer: take one, pack one, or neither.
- **How many:** the pack holds two. Nothing can be thrown out to make room.
- **When one is used:** as each fight starts, every supply comes into the hand and stays there, like a Kept card, until it's played. It's played for its cost, like any card. Once played it's gone for the run; one not played goes back in the pack.
- **Why:** the game already has one-use things, the Used-up cards, so supplies need no new data, cards, effects, pictures or sounds. The table already plays a card from the hand. Packing draws no random number, so a run that packs nothing plays exactly as before.
- **Left out:** the trader, caches and camps give no supplies, practice fights have none, and the bot never packs.

The design is in `docs/DESIGN.md` ("Supplies") and in the design note.

## What the contract says (`08f18d5`)
- The run gains a pack, with `PACK_SIZE` set to 2, and a new choice written `pack 1` in a record. Packing makes a CardPacked event, and the pack choices are listed after the take choices.
- A fight's supplies come into the hand after the shuffle and stay as Kept cards do. As the fight ends, any supply that was played leaves the pack, matched by its card number.
- The new words, the cue (the one a card taken plays), the Pack buttons, the "Supply" mark on the table and the runner's show are all specified.
- Its strongest test holds all six golden records to 198 hashes, one after every choice, taken from the code at `aa22c95` before anything changed.
- Nothing changes in the data or its fingerprint, `RULES_VERSION` stays 4, and no golden record or batch changes.
- I also ran the bot over 2,000 seeds on `pilot`'s runner and on the branch's: every line and every record came out the same.

## How each agent did, and what I sent back
- **Contract writer:** thorough. It proved its cases with throwaway code and 18 planted mistakes, and found that a Chapter 26 contract test would block any builder. Its tests can't tell a supply removed by card number from one removed by card id, a gap the reviewer found. I approved the Chapter 26 change and said yes to its two offers, the show's mark and the cue. I sent it back once to build the web preset as well.
- **Builder:** good work and honest. The pictures look right. It said plainly that its three own tests weren't seen failing first. It took 80 minutes against the hour I asked for.
- **Reviewer:** the best value per minute. I started it on the contract while the builder worked, then on the merged build. Its own trial program played the seven situations the contract never reaches, and all came out as designed. It found one real gap: the builder's soak never checked what a fight leaves in the pack.
- **Sent back:** that soak gap went to the builder. Two checks alone didn't catch a by-id removal; it took giving every run a deck copy of each supply's card before the planted wrong rule failed. I didn't amend the contract for the by-id gap, because the code was already right and proven.

## What I'd do differently
- Put the by-id case in the contract from the start, since two of the same card is a normal situation in the game.
- Check that a situation can happen before asking about it. My builder brief asked how often Chapter 16's soak packs, and it never can. The first build's lead wrote down the same lesson.
- Keep my verdicts out of the reviewer's folder until it's done. It read them by accident and said so.
- Hold the builder closer to time.

## Commits on `supplies`
- `08f18d5`: the contract, with the design and the hash list
- `c2a4a3a`: the builder's work, merged as `7e7685d`
- `80d343f`: the soak fix, merged as `9df305a`
- `64c4090`: my handover

The builder's copy is `C:\LCPPBBG\WITH AI\pilot-supplies-pack`, on `supplies-pack`.

## Time and tokens
| Who | Tool uses | Time | Tokens (harness figure, a session running total) |
|---|---|---|---|
| Contract writer, 2 passes | 288 | about 71 min | 532,596 |
| Builder, 2 passes | 245 | about 109 min | 479,777 |
| Reviewer, 2 passes | 73 | about 15 min | 272,942 |
| Agents together | 606 | about 195 min of agent time, some of it in parallel | about 1.29 million |

My own run was 00:41 to 04:26. My own token count isn't reported to me.

Everything is in `C:\LCPPBBG\WITH AI\evidence\ch31\pilot\lead`, word for word: the design note, the briefs and follow-ups, the reports and both sets of verdicts. The builder's pictures are `reward_pack.png` and `table_supply.png` in `<scratchpad>\ch31\pictures`.
