# Part 5 review

Reviewed `git diff 45961f8 b09cb21` and the commits in between. File and line
references are to `b09cb21` unless a commit is named.

## Bugs

1. **Must fix — Numbers trusts reported outcomes after replay.**
   `src/runner/Numbers.cpp:29`, `:79`, `:110` and
   `src/runner/Tally.cpp:408`. Numbers checks only the summary's first line
   and uses the end and level from `runs.txt` to count wins, losses and
   winning decks. A lost run can be relabeled `won` with the original
   hash, and changing only the level of a loss can move it across the
   late-loss threshold. The hash still matches the replay in both cases.
   Numbers can also print a summary whose win and loss totals disagree with
   its own tallies. Check the replayed phase and level against each row,
   require stopped rows to describe unfinished runs, and cross-check the
   summary's range and outcome counts against the rows. Keep supporting
   the selected subsets the Chapter 27 tests assemble.

2. **Must fix — The long job accepts a finished batch under the wrong
   experiment name.** `tools/longjob.ps1:221`, `:266`, `:366`,
   `:377` and `:471`. Exchange two cards' completed `take` folders
   and the count, seed, fingerprint and comparison checks can all pass.
   Both folders used base data, and the summary is compared only to its
   copy in `numbers.txt`, without checking which card the slot was
   supposed to take. Exchanging two find folders also passes the
   distinct-fingerprint check. On resume, the runner hash in `job.txt`
   is never checked, so replacing the job's copied runner can mix bot
   versions without changing the data fingerprint. Pin the runner and
   the copied data in a job manifest. Validate each slot against its
   expected flags and exact data, including the intended starting find,
   both before promotion and when reusing it.

3. **Must fix — Retuning silently changes what a version 4 practice record
   replays.** `src/rules/SavedFight.h:28`, `src/rules/Record.h:45` and
   `src/runner/main.cpp:276`. A saved practice fight names its foe,
   deck and finds, then stores the rules version and choices. Both the
   Windows and Node runners rebuild the fight against the data loaded
   now. For example, a version 4 practice record which gives and plays
   Gaff Hook from before Round 2 can apply the same choices with a
   12-damage hit where it originally dealt 8 before modifiers. A record
   can also stop replaying if a retune changes which later choices are
   legal. With the owner's approval, bind new practice records to their
   data fingerprint and define how to identify older records whose
   source data is unknown. Keep a fixture from before a data-only retune
   and exercise refusal and replay with the matching data on both runners.

4. **Must fix — A drawn target can resolve to a different enemy while
   playback is still running.** `src/screen/table/CardTableInput.cpp:198`,
   `:294`, `src/screen/table/CardTable.cpp:250` and
   `src/screen/table/TableEnemies.cpp:305`. Drawing drops a fallen enemy
   once its timed fade ends, and recenters the survivors. The hit test
   uses `onTable(now, 0)`, which still reserves the fallen enemy's slot
   until playback settles. Killing the leftmost of three enemies while
   Tally Stick queues its draw leaves time to aim a second card. A point
   over a visible survivor can resolve to a dead slot or a different
   living enemy. The new highlight uses that same hit test, and a drop
   can reject the shot or spend it on the other enemy. Use the same
   timestamped enemy layout for rendering, targeting and hit testing.
   Exercise a click and a drag after a death fade while later beats
   are still queued.

5. **Should fix — Resume can leave old workers running or skip broken
   batches indefinitely.** `tools/longjob.ps1:30`, `:148`, `:216`,
   `:377`, `:469` and `:497`. A relative `-Out` produces a relative
   `$runner`, so it fails comparison with the absolute path from
   `Get-Process`. A worker left by a stopped job can still hold or write
   files while resume removes its `.playing` folder. Separately, a
   final-named batch with missing `done.txt` is always skipped. A missing
   base or find then supplies a null key to the fingerprint table, which
   can abort the results pass before it writes the diagnostics. Resolve
   the output path at entry and wait for owned workers to exit before
   cleanup. Validate finalized folders before skipping them. Quarantine
   or report incomplete ones and make a missing slot yield a named
   failure in the results.

6. **Should fix — Stopped batches can show met targets and add the cost of
   unfinished fights.** `src/runner/Tally.cpp:287`, `:323` and
   `src/runner/TallyLines.cpp:124`. Chapter 27 excludes a stopped run's
   unfinished fight. Health is added as each damage or heal arrives,
   whereas fights and turns are counted only on `FightWon` or
   `FightLost`. The average health cost can therefore include damage
   from a fight absent from its denominator. A stopped run also has no
   veto on any `target ... yes` line, despite `docs/BALANCE.md:13`.
   Accumulate fight health locally and publish it with the other totals
   on the fight's end. Preserve the diagnostics and make all targets
   `no` when there is a stopped run.

7. **Should fix — The winning-deck target overlooks alternate starting
   decks.** `src/runner/TallyLines.cpp:101` and
   `tests/contracts/Chapter27Count.cpp:460`. A copied tuning may start
   with an ordinary card, as `docs/DATA.md:200` permits. If that card is
   in every winning deck, this code reports `target decks no`. The
   target in `docs/BALANCE.md:110` excludes the actual starting cards.
   The test's recount makes the same assumption. Use the starting deck's
   IDs, normalized the same way as the deck counts, and test a copied
   tuning with an offered-rarity starter at the 90% boundary.

8. **Should fix — Compact intention plates can run under the next enemy
   row.** `src/screen/table/TableLayout.cpp:81`, `:127` and
   `src/screen/table/TableEnemies.cpp:264`, `:380`. Compact rows are
   194 units apart. In a five-enemy layout, Bleed, Shaken and Exposed
   take three chip rows in one 151-unit text column. The upper plate then
   starts 158 units into the row and its main line alone takes the bottom
   to 204, before move parts or a hit count. The lower panels, buttons or
   hand can paint over that space, and the compact intention tooltip
   stops at 182 units even where the plate continues. This can occur
   with the Swarm Mother's summons and the existing area status cards.
   Give compact panels a vertical budget, and derive the plate's hit area
   from the same layout that draws it. Test overlapping rows, multiple
   chips and a multi-hit intention together.

9. **Should fix — The Round 3 draw guard leaves another way to recycle a
   card indefinitely.** `src/bot/Bot.cpp:173`, `:194` and
   `src/rules/FightSteps.cpp:54`, `:70`. With valid alternate data,
   two copies of a zero-cost skill that gains 1 Light, loses 1 Light and
   draws one can alternate. Start at Light 2 with one copy in hand, the
   other alone in discard and no draw pile. Ready's Light branch sees
   the positive effect and picks it before asking `cardToDraw()`. The
   effects leave Light unchanged and the play swaps the two copies.
   The batch's choice limit catches it, but the cold never gets a turn.
   The known four Limelight runs are handled by the new draw guard.
   Ask the owner to decide a deterministic progress rule for such
   cycles within a turn, with a small alternate-data integration case.

10. **Should fix — Discovery mends have no preview in the text player.**
    `src/runner/ShowChoices.cpp:123` and
    `src/screen/run/TraderDiscovery.cpp:353`. At Still Water
    (`data/discoveries.json:41`), the screen shows the original card
    beside its mended form. The same `option <n> <card>` in
    `runner show` says only which card it would use. Someone playing a
    second balance run through show has to guess what the mend buys,
    including changes to cost alone. Use `words::mendWords()` for an
    option with a MendCard outcome and test the same choice in both
    interfaces.

## Broken rules

11. **Should fix — Runner code reads past the front's public observations.**
    `src/runner/BotRun.cpp:75`, `src/runner/RunReplay.cpp:25` and
    `src/runner/Tally.cpp:111`, `:313`. The architecture reserves the
    state behind the front for the tests at `docs/ARCHITECTURE.md:59`.
    The new code reads `RunState` for phase, deck, stock and current
    place. `tests/CheckViews.cmake:52` omits the runner, so the check
    passes. The bot itself receives the phase's View, catalog and legal
    choices and has no state access. Use a View or events for these
    observations. The full map needed for the balance totals is already
    available from the generated setup at `src/runner/Tally.cpp:100`.
    Add the runner to the check once its state reads are removed, or
    record a narrow owner-approved exception for the balance reader.

12. **Should fix — The seam commit also changes protected behavior.**
    `tests/contracts/Chapter23Tests.cpp:91`, `docs/BOT.md:48`,
    `:50`, `docs/WORDS.md:31` and `tests/contracts.sha256:1`.
    `bd5f750` changes the Chapter 23 expectation from seven to eight
    buttons, changes which enemy the bot aims at for Light and draw, and
    extends how long the Light's explanation is shown. It refreshes the
    hashes in the same integration commit. The title count follows the
    Journal button already specified by the owner's Chapter 28 contract,
    and the Light duration is recorded as an owner decision. The
    targeting change still needs a record of the owner's approval.
    Confirm that approval before treating the refreshed hash as
    authorization. Keep the Chapter 23 count in step with the
    approved title contract. The Round 1 and Round 3 contract changes
    have owner decisions recorded in `docs/DECISIONS.md`.

13. **Could fix — The shared reward advice has two owners in code.**
    `src/runner/Show.cpp:264` and `src/screen/run/RewardCamp.cpp:28`.
    Both give the same advice about taking no card and drawing the deck's
    best cards more often. The standing orders put words said by both
    surfaces in `words`, and an edit to either copy can now leave the
    other behind. Move the common sentence through the words part with
    the owner's approval for any shared header change.

## Missing checks

14. **Should fix — Duplicate seeds inflate a paired judgment.**
    `src/runner/RunsFile.cpp:61`, `:99` and
    `src/runner/Compare.cpp:58`. Two files with one seed repeated 1,000
    times are accepted as 1,000 paired observations. A single win
    difference can clear both the sample size and significance thresholds.
    The reader also accepts seed values above the batch's 32-bit limit.
    Validate unique in-range seeds and a nonempty input. Add equal-order
    malformed pairs to the refusal tests. Keep the existing check for
    different order between two valid lists.

15. **Should fix — The long job checks arithmetic that can agree with a
    wrong verdict.** `tools/longjob.ps1:275`, `:308`, `:320` and
    `:406`. Equal amounts added to both exclusive win counts leave their
    difference correct while changing the significance threshold.
    Losses can be moved between levels without changing their sum.
    Target lines are echoed, and a trial with all verdicts `too few`
    prints `No card is better left untaken: yes`. Round 3's separate
    inspection actually recounted the pairs and losses per level
    (`docs/balance/round-3.md:53`). Put those independent checks in the
    job, check the target lines and leave failed, void or too-small
    judgments unresolved in the target summary. Add small fixture tests
    for this pass and resume so they fit the ordinary checks.

16. **Should fix — The golden batch leaves the production stop path and
    the known leaning regression outside its coverage.**
    `tests/contracts/Chapter26BatchTests.cpp:120`, `:206` and
    `tests/engine/BotRulesTests.cpp:213`. The ten-seed default batch is
    correctly compared to the checked-in rows in each preset. The old
    stop fixture now tests that the cold ends its fight. The new
    Limelight case checks one bot decision on a replayed position. Neither
    goes through the production runner's 1,000-choice stop, checks that a
    later seed still runs, or checks that a whole `--take limelight` run
    stays fixed. Keep the golden and the one-choice regression. Add a
    tiny deliberately recycling batch for the runner's cutoff and
    continuation, and a targeted single-seed batch such as 18190 with
    `--take limelight` for the end-to-end regression.

17. **Should fix — The old-save case never exercises setting a save aside.**
    `tests/engine/RecordVersionTests.cpp:29`,
    `tests/CheckRunner.cmake:117` and `tests/CheckBrowser.mjs:531`.
    The first two use the version 2 fixture. One calls rules replay
    and the other checks the runner's diagnostic. Neither enters the
    game's Continue flow, and the browser check reloads a current save
    it has just made. The Part 5 version 3 fixture therefore does not
    cover the upgrade that Part 5 ships. Test the actual load path with
    that fixture and a same-version record with an older fingerprint.
    Check the title's offer and message, the Windows archive's bytes,
    and the browser slot before and after starting a new expedition.

18. **Could fix — The mended-card test can accept a combat downgrade.**
    `tests/engine/MendedTests.cpp:26`, `:52` and
    `src/rules/FightEffects.cpp:28`, `:137`. The test compares
    `amount * times`. A Double Jack+ changed to 16 once would pass
    against the plain card's 7 twice. With 3 Might, those hits deal 19
    and 20 respectively before Guard. Keep the hit count fixed in the
    automatic comparison for effects that depend on it. Where changing
    the hit count is intentional, cover the change with a fight case.

## Trouble later

- **Could fix — The handoff and table layout description are stale.**
  `docs/HANDOFF.md:59` still calls the changes and golden files
  uncommitted at the end of Part 5. They are in `a1da0da` and
  `b09cb21`. `src/screen/table/README.md:57` describes a single row
  for a compact fight and says ordinary boxes include the dead.
  `src/screen/table/TableLayout.cpp:81` uses two compact rows, and
  `src/screen/table/Shown.cpp:174` keeps the dead only through the
  fall. Update the handoff and the table description when implementing
  the review fixes.

## Behaviors to keep

- The bot selects entries from the front's `allowed()` list. That list
  uses the same `canApply()` checks as the settled table and the run
  screens, including the camp and discovery picker. The runner's
  `--stall` deliberately filters its own list and keeps End Turn.
  Hidden intentions stay absent and the draw pile is sorted by card
  number before it reaches the bot. Estimating a hidden attack from the
  catalog is the documented heuristic.
- Version 3 expedition saves are refused before any choices are applied.
  Windows tries to set them aside and the browser leaves them in its one run
  slot until a new expedition saves over them. Version 4 expedition
  records still reject a data-only retune by fingerprint on Windows and
  in Node. Empty or omitted starting finds deliberately preserve the
  existing fingerprint. A job's archived data and exact runner are
  needed to reproduce a bot's picks from a seed. With the matching
  data and rules, replay uses the recorded choices independently of
  the bot.
- The Journal records a move only if the pre-choice View named it and
  the events confirm it happened. The game keeps Journal data with
  volumes and `runner show` rebuilds its own Journal from the record.
  Neither affects the hash or bot. A Light change describes what already
  happened, so it can name its cause without exposing a future plan or
  filling a Journal entry. The paired mend screen reuses the
  hand's card renderer and checks the original deck index through the
  front.
- The paired significance formula in `compare` uses whole numbers and
  its boundary is tested. Its low-level counts treat a stopped end as
  a non-win, as specified. The long job's verdict for a pair with a
  stopped run is void. Preserve the distinction while tightening both
  tools' checks.

## Coverage and verification

- Read in full the bot's three implementation files, the legal-choice
  enumeration, the runner's batch, bot driver, comparison, runs-file
  reader, numbers and tally implementations, the long-job script, the
  Journal implementation, the mend picker and the enemy layout changes.
  Traced the new Journal and Light wiring through the run, practice,
  replay and show entry points, and the expedition and practice save
  gates on both platforms. Read the golden-batch case, the Chapter 27
  comparison, starting-find and stalling cases, and the Chapter 28 bot
  cases in full. Cross-checked the named code against the standing
  orders, the relevant part READMEs, the contracts and their hash history.
- Skimmed the remaining rule engine, content and balance data, the
  general screen drawing and platform plumbing, the supporting tests and
  the round reports outside the sections cited. Used the map to find
  entry points. Left the vendored code and asset inventory outside the
  review. The example failures are from tracing code. The long job was
  left unrun.
- `.\check.ps1` passed from this checkout. Debug, Release and
  AddressSanitizer each passed 15 CTest checks. The web preset passed
  all 20. The headless Edge check also passed, including replay and
  Carry On of the browser's new expedition.
