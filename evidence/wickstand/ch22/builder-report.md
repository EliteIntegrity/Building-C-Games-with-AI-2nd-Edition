# The Builder's Report, Wickstand's Chapter 22

26 November 2026. A fresh builder, from `brief.md`, on `main`. The harness's counters: 79 tool uses, about 23 minutes and 266,153 tokens. What it said, word for word:

---

I've done all four parts of the brief: a README for each part, a map made from the files with a CTest check that keeps it current, shorter standing orders, and a handover. `.\check.cmd` ended with "check: all 3 presets built, and every check passed with each" and exited with 0, with 20 of 20 CTest checks passing in each preset. Nothing is staged or committed, and I didn't touch the three worktrees.

**Nothing in play changed.** In the code I changed first comments only, plus three tests added to `CMakeLists.txt`. No file in the contract and no golden run's fingerprint changed, and `tests/contract.txt` is untouched.

**What I added or changed**
- **The parts' READMEs.** Each of the seven has one in `src/<part>/README.md`. Each says what the part does, what it may use, its front, where to start reading, its files, what to know before changing it, and its tests. What `AGENTS.md` said about each part moved into its README.
- **The map.** `docs/MAP.md` lists 126 files of code, folder by folder, each with the first paragraph of its first comment. `tests/map.cmake` writes it with `cmake -D TOP=. -D WRITE=ON -P tests/map.cmake` and otherwise checks it. Like the other checks, it runs three ways in CTest: `map`, `map-finds-faults` (planted faults in `tests/map`, 9 found as expected) and `map-fails-on-nothing`.
- **What the check catches:** a file whose line in the map is stale, missing or for a file that's gone; a file of code with no first comment; and a kind of code it can't read comments in yet, such as a web page. I also tested it on a changed copy of the game, and it caught each change.
- **One addition beyond the brief, for you to keep or drop:** the check also fails when a part has no README, or its README doesn't name one of the part's files. Without it, the READMEs' file lists could go stale silently. Removing it is one block in `tests/map.cmake`.
- **The standing orders.** `AGENTS.md` keeps the rules, the commands and where to read more, and went from 447 lines (4,424 words) to 324 (3,004). New rules say every file starts with a comment that says what it's for, its part's README names it, the map is never edited by hand, and every session ends by bringing `docs/HANDOFF.md` up to date.
- **The handover.** `docs/HANDOFF.md` covers what the game is, how to build and test it, what matters most, and where it stands. What's left includes drips, glowcaps, the results' timing, the drift after a fall and the results' list of upgrades, plus the gamepad, the bot and tools, balance and the browser build. It ends with the first task: explain back how one part works before changing anything.
- **Also updated:**
  - `docs/ARCHITECTURE.md`: line counts, the fifth check, and the `docs` row in its folders table.
  - `docs/DECISIONS.md`: a new decision 25, saying why the documents and the map exist.
  - The comment in `CMakeLists.txt` that lists the checks.

**What the new check found on its first run.** I ran it on the tree as it was, before any READMEs or map existed. It found 8 faults: the seven parts had no README, and `docs/MAP.md` was missing. All 126 files of code already had a first comment. Reading the map it made showed 9 weak ones, which no check can judge, and I fixed them:
- `CMakeLists.txt`'s first comment was only a title. I rewrote it to say what the file is for.
- Eight first paragraphs ended mid-sentence: the five check scripts ("CTest runs it as"), both tools ("Run it from the build's folder as") and `src/rules/record.cpp` ("A record looks like this"). I split each so its first paragraph stands on its own.

**What the documents still get wrong, which I didn't fix**
- **`docs/ARCHITECTURE.md` describes some plans as if they were built:** the app's gamepad and stick, glowcaps in the world, a drip event, "The bot plays short runs", and the bot living in `tools`. None exists yet. I left that wording alone, but the handover and the READMEs say what's missing.
- **An out-of-date example:** the sample record in `src/rules/record.cpp` says `version 0.3.0`, but the game is at 0.4.0.
- **No first comment possible:** `CMakePresets.json` is JSON, which can't hold comments, so the map leaves it out and says so.
- **What the check can't judge:** it only knows a first comment is there and matches the map, not whether it's any good. Only each README's file list is checked; the rest of each README is hand-written and can drift.

Files are in C:\LCPPBBG\WITH AI\wickstand:
- AGENTS.md
- docs\HANDOFF.md
- docs\MAP.md
- tests\map.cmake
- tests\map\ (planted faults)
- src\rules\README.md (and the same in each of the other six parts' folders)
