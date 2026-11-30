# The Builder's Report, Wickstand's Chapter 19

26 November 2026. A fresh builder, from `brief.md`, on `main` after the three branches were merged. The harness's counters: 161 tool uses, about 22 minutes and 385,932 tokens. What it said, word for word:

---

I joined up the three builders' work on `main`. The last `.\check.cmd` ended with **"check: all 3 presets built, and every check passed with each"** and exited with 0. No golden run's fingerprint changed and no contract file was touched. Nothing is staged or committed, and I didn't touch the three worktrees.

**What I changed**
- **Sound:** a paused run is now heard as held, from the flow's `paused()`, so the heartbeat and the lamp's sputters stop while it's paused (`src/sound/sound.cpp`). A new test in `tests/sound_recipe_tests.cpp` checks this through a real flow.
- **Look:**
  - **Pause screen:** "Paused", then the upgrades taken so far in two columns, each with its icon, name and levels (Field Dressing shows just a count), or "No upgrades yet". Under them goes the keys line, without "Esc quits" in the browser. It replaces the cards while it's up, and they come back as they were. It's in the new `src/look/pause.cpp`. For the browser line I added `Flow::canQuit()` to `src/flow/flow.h`.
  - **Effects:** they now wait while paused, as they already did for the cards and the dev screen.
  - **"Sound off" / "Sound on" note:** shows at the foot of the view on any screen, and fades on real time even while the run is held.
  - **Title:** shows "Best time 4:07   Runs won 2" once a run has ended. The how-to-play lines are now:
    - "WASD or the arrow keys to walk. Your pick swings on its own."
    - "Keep moving, gather sparks, and step aside when a bat hangs still."
    - "Esc or P pauses, and M turns the sound off or on."
  - **Run's end:** after the tally comes "A new best!" or the best time, then the runs won. These rows sit left and right, so they don't cover the fallen caver's ring of eyes.
  - **Words and places:** the new words are in `words.h` and their places in `fit.h`. `tests/look_fit_tests.cpp` now checks every new word, the title's line and the pause screen's columns, and `flow_pause_tests.cpp` checks `canQuit()`.
- **Docs:**
  - `AGENTS.md`: the "Who Owns What, in Part 3" section is gone. I added the save's folder and `--save-folder`, the pause and M keys, the sound's and the look's files, the sounds tool (not built in `windows-asan`), how to take pictures unseen, and current test times (about 8 s Debug, 5 s Release, 16 s AddressSanitizer).
  - `docs/ARCHITECTURE.md`: brought up to date for the flow, the save, the screens, the sound, the app, the tests, the tools and the folder table.
  - `docs/DECISIONS.md`: three new entries, 21 (the save and pausing), 22 (the sound's choices) and 23 (the look's choices and the end screen's gaps), with the review answers in each.
  - `docs/DESIGN.md`: I added the runs won to the title's sentence, since your brief asks for it there.

**What playing it unseen found**
I wrote a throwaway program that plays the real flow, look and sound together, with no window or sound. It logs every sound that starts and which screen was up, and saves pictures. Over two and a half minutes it went through the title, M, pausing with no upgrades and with several, pausing over the cards, a pause at low health, a fall, a shorter run, a win, R from the pause screen, losing focus, the dev screen over the pause screen, and the browser's pause screen. Only the pause blips played while paused, and nothing played with the sound off.

It found two small problems, both fixed:
1. After a win, the "The dark draws back." banner was drawn across "You held the dark back for ten minutes." on the results. A banner now stops showing once the results are up.
2. A comment in `src/app/files.h` gave the save's folder as `...\Roaming\Wickstand\`. It's actually `...\Roaming\Wickstand\Wickstand\`.

Not fixed, listed:
- The title has no crawlers circling the light, as the design describes. The rules do nothing on the title, so adding them would change the `wait_on_the_title` golden run.
- The end screen is still the agreed stand-in: the results come after 1 s instead of 3.4 or 4.5 s, the view doesn't drift up after a fall, and the upgrades taken aren't listed. Decision 23 records all three.
- Glowcaps and drips still don't exist in the rules, so there's no glowcap heal and no drip sound or ripples.
- In the frozen `src/sound/sound.h`, the comment on `Hearing::held` still says "once there is one, the pause screen".

**For you to decide**
1. Should the title and the results say how to quit? Esc quits on both, but neither screen says so, and the design implies the screens have quit lines outside the browser. I'd add "or Esc to quit" to the results' line on Windows only. Yes or no?
2. Should the stale `held` comment in `sound.h` be fixed? It needs a brief that allows a contract change and a new hash in `tests/contract.txt`. I'd do it with the next contract job. Yes or no?
3. Are you happy with the title's new second line? To make room for Esc and M, I dropped "choose upgrades", since the cards explain themselves.

**To check**
Run `.\check.cmd`, and look at the pictures in `<scratchpad>\ch19-merge\shots`. The best ones are `06_pause_upgrades.png`, `12_end_first.png`, `16_end_won.png` and `19_title_with_best.png`. The sound log is `play-log2.txt` in the folder above it, and the harness is `play.cpp` there; it's throwaway and not in the repo.

One more thing: while I worked, the `wickstand-sound` worktree's `sound` branch moved from 989aec7 to 5ce5623. That wasn't me.
