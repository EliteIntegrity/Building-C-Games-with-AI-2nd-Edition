# Wickstand's Dev Screen and Replay Tool, Chapter 14

20 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder with its checks committed as `ca58eca`, its standing orders, and the brief in `brief.md`, which it read from that file, word for word. It was cut off once by the usage limit and resumed after the reset. The harness's counters at its hand-back stood at 151 tool uses, 521,469 tokens and 1,797,899 ms for its last sitting. What it said, word for word:

---

The job is done: the dev screen, its three commands on the run, saving the record, the replay tool and the sixth golden run are all in. `check.cmd` ended with "all 3 presets built, and every check passed with each", with 17 checks per preset. Nothing is committed.

**What's in it**
- **The run's commands:** `setHealth`, `giveUpgrade` and `skipTo` are in `run.h`'s public part. Each acts only in play while no offer waits; otherwise only the record notes it. A skip sets the clock one step short of its time, so the next step plays that moment and the first ring comes at 2:30. Records keep the calls as lines like `health 10`, `give 8` and `skip 150`, and replays make them again.
- **Tests first:** `tests/rules_dev_tests.cpp` was written before the commands and failed to build until they existed; it now passes. `takeCard` and `giveUpgrade` share the code that raises an upgrade a level. The five old golden runs still reach their stored fingerprints, so play didn't change and the version stays 0.4.0.
- **The dev screen:** F1 brings it up and takes it down (as does Esc), and holds the run while it's up. It shows the seed, the step, the time, the fingerprint, and how many crawlers, bats and sparks are out. Its lines set health, give any upgrade, skip ahead (starting at 2:30), and save the record. I drew it offscreen and checked the pictures.
- **Saving:** a record goes to a `records` folder next to the program, such as `out\build\windows-debug\records\seed-7-step-18001.txt`. It's saved before the run moves on, so it replays to the fingerprint the dev screen showed.
- **The replay tool:** `tools/replay.cpp` builds `replay.exe` in every build. `replay <record>` prints the fingerprint in the same form as a `.fingerprint` file. `replay --seconds <record>` prints one line every 120 steps, so you can diff two outputs to find the second two runs part. It counts by steps rather than the game clock, because the clock stops on the title and jumps at a skip. A new CTest check, `tests/replay.cmake`, runs it on every golden run, on planted faults and on nothing.
- **Sixth golden run:** `tests/records/skip_to_the_first_ring.txt` walks east, skips to 2:30, and plays 8 seconds as the first ring and first pair of bats close in. I saved its fingerprint `8cbf9f5aceeb5820` after every other test passed; the golden test and the tool both gave that value.

**Things you should look at**
1. **`record.h` changed (contract).** Your OK named only `run.h`, but the record can't keep the calls without three new call kinds and a `value` field. The line in `contract.txt` is updated.
2. **`rules_golden_tests.cpp` changed (contract), comments only.** Its list of golden runs said none reaches the first ring, so I added the sixth. Easy to revert if you'd rather not.
3. Two new contract files are listed: `rules_dev_tests.cpp` and the new record. `systems.h` is untouched.
4. **The dev screen is in every build, Release too,** so a player who presses F1 can give themselves upgrades. I left whether it ships as an open question in `docs/DECISIONS.md`, along with where the browser should save records.
5. **Records save next to the program, not in the user's save folder.** That keeps them beside `replay.exe`, inside the ignored build folder, and lets tests write without touching anything outside the game's folder. The reasoning is decision 17.
6. **Other knock-on changes:** the AddressSanitizer preset now builds the replay tool too. W/S and the Up/Down arrows now send Up/Down presses, which do nothing outside the dev screen. The app's file test prints "Couldn't save ... no/such/folder.txt" on purpose.

Decisions 16–18 are in `docs/DECISIONS.md`. `AGENTS.md` has a new "Finding a Bug" section, and both it and `docs/ARCHITECTURE.md` are updated.

**How to check:** run `.\check.cmd`. In the Debug build, press F1, save a record, then run `.\replay.exe records\<the name shown>` from `out\build\windows-debug`; it should print the fingerprint the dev screen showed. I also started the real game unseen and silent for four seconds and closed it again. My scratch files are in `C:\LCPPBBG\WITH AI\wickstand\out\build\scratch\ch14`.

## A Note on the Counters

Added 20 November 2026 by the lead. The counters above cover only the builder's second sitting. Its first ran from 01:34:23 to 01:41:50 on 20 November with 68 tool uses, until the 5-hour usage limit stopped it, so the job took about 37 minutes and 219 tool uses. Its 521,469 tokens are right as given.
