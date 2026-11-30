# The Builder's Report, Wickstand's Chapter 17

26 November 2026. A fresh builder, from `brief.md`, on `main`, after John's second playtest. The harness's counters: 130 tool uses, about 26 minutes and 308,785 tokens. What it said, word for word:

---

I've done all of the brief: the cards show their numbers now and once taken, the upgrades taken so far fit beneath the cards, the results say "or Esc to quit" on Windows, and the comment on `Hearing::held` is corrected. At the end, `.\check.cmd` said "check: all 3 presets built, and every check passed with each" and exited with 0. Nothing is staged or committed.

**Pictures** (taken at 1280×720 with no window and no sound) are in `<scratchpad>\ch17-cards\pictures\`:
- `1_cards_0-28_none_taken.png`: the first level-up, with "No upgrades yet".
- `2_cards_2-42_three_taken.png`
- `3_cards_7-20_nineteen_taken.png`
- `4_cards_9-48_twenty-five_taken.png`: 11 different upgrades taken, which take three rows of the list.
- `5_results_esc_to_quit.png`

The two late pictures aren't normal play. To get late into a run, the picture program walked toward sparks and refilled the caver's health from the dev screen, so that run reached level 27 rather than the usual 13 or so. That makes them a hard test of the list's room. The program is throwaway and not in the repo (`...\scratchpad\ch17-cards\cards.cpp`).

**What changed**
- **The cards:** each card now has, below its sentence, a label for the number it changes and then "now > next". For example, Heavy Pick shows "Damage a swing" over "12 > 15.6", and Stout Heart shows "Your health" over "41/50 > 51/60". The numbers are worked out in a new file, `src/look/cards.h` and `cards.cpp`, from `tuning.h` and the levels already taken; none are typed in. The labels are in `words.h`.
- **Heavy Pick's sentence** is now "Your swings deal 3.6 more damage." I dropped "A swing starts at 12.", since the number line below it now gives the damage at any level.
- **The upgrades taken:** below the cards, under "Your upgrades", in four columns as wide as the row of cards. Each shows its icon, name and levels, as the pause screen does. To make room, the heading and cards moved up, and the line on how to choose moved down to just above the note at the foot.
- **The results:** say "Press Enter to go again, or Esc to quit" where the game can quit, and the old line in the browser.
- **The contract:** I fixed only the `Hearing::held` comment in `src/sound/sound.h`, and swapped its line in `tests/contract.txt` for the new hash.
- **Tests:**
  - The test that a sentence's numbers match the tuning stays.
  - A new test checks every number a card can show against what the rules themselves give for the same levels. It caught both faults I planted to try it.
  - The fit tests now cover the labels, the number lines, the four-column list and the order of things down the choice screen.
- **Docs:** I updated `DESIGN.md`, `ARCHITECTURE.md` and `AGENTS.md`, and added decision 24 to `DECISIONS.md`.
- **No run changed:** I didn't touch the rules or any golden run, and no fingerprint changed.

**What I chose**
- **Where the numbers are worked out:** the game code that does this math is closed to the screen-drawing code, and opening it would mean changing the rules' fixed files. So the cards work the numbers out themselves, and the new test keeps them matching the rules.
- **Bright Lamp:** shows the light's reach at that moment in the run, in whole pixels, leaving out the brief flare a new level gives. That number falls as the run goes on.
- **Second Wind and Backswing:** Second Wind shows healing a minute (0 > 15). Backswing shows swings each time (1 > 2).
- **The ">" sign:** it stands in for an arrow, because the font has no arrow and the font's list of letters is a contract file.
- **Where the list goes:** there is only 64 pixels of room at each side of the cards, too little for names, so the list goes below them rather than beside them.

**For you to decide**
1. **">" or "to":** should the cards say "12 > 15.6" or "12 to 15.6"? I'd keep ">", which reads as an arrow at a glance, though someone could read it as "more than".
2. **The first level-up:** at the first level-up, the list just says "No upgrades yet", as the pause screen does. I'd keep it so the screen looks the same each time, but it could be left off until something is taken.
3. **The results:** the design says the results list the upgrades taken, and they still don't. It could reuse this list, but I left it out because it wasn't in the brief.
