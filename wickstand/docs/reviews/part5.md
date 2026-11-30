# Part 5 review

Reviewed `dc8cf40..f949344`. Line references are at `f949344`.
The long job can certify inconsistent parts and cannot establish that all
parts came from the same bot build. Fix those checks before relying on
the next long job's verdicts.

## Coverage and verification

- **Read in full:** the bot, its sight and reaction code, the batch tool
  and the long-job scripts, the replay CLI and tally, the flow's arc and
  the look's new signs, the changed drawing paths, the CMake targets and
  CTest registrations, the bot border checks, and the new bot, tally,
  replay CLI, arc and signs tests. I traced keyboard commands, card
  locking, replay calls, the pick's targeting and bat and damage events
  through the existing game code.
- I read the standing orders, handoff, design, architecture, long-job
  plan, decisions 31–34, and the bot, flow, rules, look and base READMEs.
  I reviewed the contract and fingerprint diffs and the lamp
  expectations. I skimmed the map and earlier decisions, the bulk of the
  recorded inputs, the relocated checks unrelated to Part 5, and the
  unchanged app, rendering, sound and art internals.
- `check.cmd` ended with “all 4 presets built, and every check passed with
  each”. CTest passed 29/29 on Windows Debug, 29/29 on Windows Release,
  27/27 with AddressSanitizer and 37/37 on web, including both live
  cross-build replay comparisons. The two batch smoke tests' summaries
  and four records matched byte for byte across Debug, Release and Node.
  The multi-record tally for `stand_still` and `wander` also matched on
  Release and Node. Node refused the original 0.4.0 fixture in all three
  replay modes, as did the Windows checks and the tally probe.
- I probed the validator with in-memory summaries and ran read-only CLI
  probes against existing files. I left the long job unrun, used the
  checked-in fixtures for replay, and reviewed the visual findings from
  code without running a browser playtest.

## 1. Bugs

### 1.1 The long job can pass on inconsistent parts — **must fix**

**Where.** `tools/longjob.ps1:115–120,125–136,153–172,182–249,293–319`.

`Read-Batch` merges the rows, headers and footers before validation.
`Test-Batch` checks the seed set and summed outcome counts for the whole
batch. It never requires one header and one footer per part, compares a
part's stated starting seed and run count to its assigned slice, or
reconciles each footer with its own rows. An existing part directory is
skipped on resume before any of those checks. I passed `Test-Batch` two
one-run parts' worth of data with missing headers, `999 runs` in each
footer and swapped win and fall totals. It reported zero problems and
found zero versions. Seed rows can also be exchanged between parts while
leaving the batch-wide seed set intact. A bad part can therefore produce
the same “Every check passed” result as a good one. When a check does
find missing or bad data, `Show-Results` still calculates aims and most
paired verdicts from it. A missing seed effectively becomes a loss in
the comparison.

**Fix.** Parse and validate each part before merging it, both at promotion
and on resume. Require the expected header and footer, exact range and
one row per seed, matching per-part outcomes, and a record for each
successful run. Publish a verdict only from validated, complete inputs.
Add small fixtures with swapped slices, missing or duplicate headers and
footers, and cancelling count errors. Those checks need no played runs.

### 1.2 A resumed long job cannot prove the bot build it used — **must fix**

**Where.** `tools/longjob.ps1:43–83,244–249,293–299,375–391`,
`tools/batch.cpp:245–249`, `docs/DECISIONS.md:426–435`.

The manifest records the copied executable's hash but the resume path
never reads it back. A replaced executable can fill missing parts beside
old ones, and copied-in summaries are accepted if their version and flags
match. This already matters at 0.5.0. `ba104ef` and `f949344` print the
same game version, and their bots make different decisions after Long
Haft. Also, the initial manifest reads the upgrade names and commit from
the checkout and copies whatever Release binary happens to exist. Those
can describe different sources even on a fresh job.

**Fix.** Check the frozen executable against its manifest before using
it. Bind each finished part to the job's executable hash and arguments
and verify that information on resume. Take the supported upgrade names
and any build identifier from the copied executable or its build output.
Keep the bot build identifier separate from the replay version. A bot
change by itself correctly leaves 0.5.0 records playable.

### 1.3 The bot can hunt creatures whose eyes the look omits — **should fix**

**Where.** `tools/bot/see.cpp:23–45,121–149`,
`src/look/look.cpp:80–108,313–318`, `src/look/light.cpp:280–324`,
`tools/bot/bot.cpp:230–264`.

The look uses flickering reach and suppresses blinking eyes. The bot
checks steady reach and gets an exact location and kind even when those
eyes emit no light. Late in the run, a crawler near the eye cutoff is
inside the bot's 200-pixel hunting range. The bot can steer toward it
through the dim band while its eyes are absent. The discrepancy also
goes the other way. The renderer's tell ring can extend into the view
from a bat whose center the bot's ten-pixel margin rejects. The sight
tests check the duplicate geometric approximation against itself, so
they cannot detect either discrepancy. The README deliberately leaves
flicker and blinks out of the bot's inputs, but that currently gives it
positions during the missing cue as well.

**Fix.** Define the observable cues with a shared, deterministic
projection that needs no SDL, and check that it drives both sight and
drawing at the edges. If the owner wants persistence through blinks,
carry forward the last observed position or document and test the
allowed approximation. Avoid passing renderer wall-clock time into
headless decisions.

### 1.4 The two reaction delays can show one bat twice — **should fix**

**Where.** `tools/bot/bot.cpp:137–175,178–208,239–260`,
`tests/bot_tests.cpp:102–151`.

When the older sight still shows a bat swooping and the newer sight
already shows that same bat fluttering, `metLate` appends both. The same
turn can make the bot hunt the spent bat and dodge its older position at
once. The hunt contributes to the direction of the dodge, including
which side to take when it is on the swoop line. The 18-frame overlap
follows from the two delays. The current reaction tests replace a calm
sight with only one bat state at a time and never follow a bat through
the transition.

**Fix.** Associate sightings of the same visible bat and resolve its
state once before steering. Preserve the two delays for the rest of the
sight and add a tell-to-swoop-to-spent test with the bat close enough to
hunt. Compare bot results after this change if using them for balance.

### 1.5 Ignored card presses advance the random choice stream — **should fix**

**Where.** `tools/bot/batch.cpp:79–104,140–159`,
`src/flow/flow.cpp:120–131,267–270,300–317`, `src/rules/upgrades.cpp:67–85`,
`tests/bot_play_tests.cpp:117–165`.

The bot issues the number-key order every frame once it sees the offer.
The batch draws an override even while the flow rejects the press. With
the default timings, there are 36 such attempts before the first press
that can take a card. With no lean, all 36 advance the card stream. An
offer that forces `--take` consumes none, and `--shun` can consume more
than one per attempt. Thus a change to card animation lockout or bot
press timing can change a run's later accepted cards without any change
to the offers themselves. A failed rejection loop falls back to the
bot's choice. If all three slots are Field Dressing, which the rules use
to fill exhausted offers, that fallback also violates `--shun
field_dressing` silently.

**Fix.** Draw once when the current offer can actually accept the bot's
order. Draw a slot from the allowed slots directly, and report when the
allowed set is empty. Test the RNG progression across rejected presses,
back-to-back offers and forced choices. This changes the batch player
and its balance results. Existing records already contain their choices.

### 1.6 The batch CLI rejects valid seeds and accepts an overflowing count — **should fix**

**Where.** `tools/batch.cpp:72–93,107–118,254–255`,
`src/flow/flow.cpp:38–45,325–328`, `src/rules/record.cpp:45–50`.

I passed `--first 18446744073709551615`, a valid record seed. Release
rejected it as “not” a whole number, because the parser rejects every
20-digit value. New-game seeds can use the full 64 bits. In the other
direction `--runs 9223372036854775808` passes the 19-digit parser and
becomes a negative `int64_t`. The run loop then does nothing and the
success path can print a zero-run summary. Very large combined values
can wrap the seed interval as well.

**Fix.** Parse the seed and run count into their actual types using
`from_chars`. Reject nonpositive counts and intervals whose last seed
would wrap. Test both integer limits, zero runs and a wrapping interval.

### 1.7 Tally counts skipped time as play and unresolved swoops as dodges — **should fix**

**Where.** `tools/tally.cpp:56–80,124–155,188–197`,
`src/rules/run.cpp:298–313`, `src/rules/step.cpp:29–50`,
`src/rules/bats.cpp:319–346`, `tests/tally_tests.cpp:73–85,109–133`.

The tally uses the final game clock as the rate denominator. The shipped
`skip_to_the_first_ring` fixture takes about eleven seconds of play, yet
the CLI reports 2:37 played and divides damage and kills by that time.
The clock is the right value to report for where the record ended. It
includes jumps that the player never played. The other lost distinction
is `swoops - swoopsHit`, which labels every start without a damage event
as dodged. That includes an active swoop when a partial record ends, a
swoop cut short by the fall, and one that crosses an invulnerable caver.
It can overstate how successfully the player reacted. The aggregate also
labels every record other than a win or fall as “still going”, including
the `wait_on_the_title` fixture it reports individually as “never lit”.

**Fix.** Accumulate played ticks from clock advances caused by `Step`,
keeping the endpoint clock separately. Report dev-assisted records as
such in comparisons. Report “no hit recorded” for the existing count
or track each resolved swoop and say which ended without damage. Add a
skip fixture, a partial record ending during a swoop, and a settled
swoop with no damage. Count never-lit records separately. The current
golden test also counts post-end swoops without asserting that any
occurred. Today `moveBats` prevents them, so the test would pass if the
tally dropped its phase filter.

### 1.8 The batch can miss a late write failure — **should fix**

**Where.** `tools/batch.cpp:219–224,261–279`,
`tools/longjob.ps1:115–120,156–161`.

`writeFile` checks the stream before close. A buffered write that fails
when the file closes can leave a short record alongside a successful
summary. The long job currently checks that the summary has a closing
line before promotion and never looks at the corresponding record.
This is a risk for the job's roughly one gigabyte of output, especially
since those records are how individual seeds are checked again.

**Fix.** Close and check each record before counting the run in the
summary. Where restarts are expected, publish complete files by rename.
Have part validation check the promised records as in 1.1.

### 1.9 The arc can draw a seam in a full circle and retain the last run's aim — **could fix**

**Where.** `src/look/signs.cpp:46–59`, `src/look/light.cpp:349–389`,
`src/look/look.cpp:111–125,292–300`, `src/flow/flow.cpp:153–161,325–334`,
`tests/look_signs_tests.cpp:75–104`.

`spansOf` returns the endpoints of a full turn, then `drawArc` subtracts
them and checks the rounded difference against `kTau`. At an aim of
`0.92f` that difference is `6.283185005f`, just under `kTau`, so the
renderer draws the radial edges over each other on a ring that should
have none. Restart from the pause screen also goes straight into
Lighting, without an intervening frame that clears `arcUp_`. The new
run's arc begins by turning from the previous run's aim.

**Fix.** Carry whether a span is closed from `spansOf` to the renderer
and use that for radial sides. Clear the aim history in `startRun`.
Cover a rotated full circle and restart from pause in the relevant
tests.

### 1.10 A nonpositive part size can hang the long job — **could fix**

**Where.** `tools/longjob.ps1:13–29,87–93,335–337`.

With positive `-Seeds` and `-Part 0`, `Get-Parts` never advances. A
negative part size steps away from the limit. Zero seeds instead leaves
the reporting path dividing by zero. These are public parameters for
the trial run, and the script does work in the output folder before it
reports invalid values.

**Fix.** Validate positive seed and part counts before creating anything.
If zero workers means automatic, reject negative workers explicitly.

## 2. Broken rules

### 2.1 The bot border check lets forbidden project headers through — **should fix**

**Where.** `tests/borders.cmake:78–85,283–330`,
`tests/borders/bot/bot.cpp:1–19`, `tests/borders/bot/sight.h:1–9`.

The sight and decision restrictions only run when an include was written
with quotes. `#include <rules/world.h>` then falls through to the
general bot allowlist, where `world.h` is a valid front. Likewise
`#include <flow/flow.h>` in the decision file and `<bot/batch.h>` in
`sight.h` bypass the restricted boundary. The compiler already has both
include roots. The live bot does use the intended headers. Its check
can pass after the very dependency it claims to prevent is added.

**Fix.** Enforce project-header allowlists by header name regardless of
delimiters, and reserve the standard-library exception for standard
headers. Add angle-bracket variants to the planted faults.

The contract review found no unauthorized contract edit in the range.
The changed contract entries, lamp assertions and record version lines
are all in the owner's balance commit `7817a10`, with matching hashes.
The old 0.4.0 fixture has the exact blob of the pre-balance record.
There are no further rules-front, contract or fingerprint changes in
`ba104ef..f949344`.

## 3. Missing checks

### 3.1 The purported golden batch is only an exit-code smoke test — **should fix**

**Where.** `tests/checks.cmake:108–122,139–148`,
`tests/bot_play_tests.cpp:84–104,117–132`.

`batch` and `batch-random-cards` run a standing-still player in persistent
build directories and only check exit status. They pass if an executable
returns zero without writing a single output. Neither checks the seed
rows, the accepted choices, fresh records, the recorded results, or the
same generated run across platforms. The in-process bot test does
compare a run to its replay and an independent same-seed rerun, within
one binary. The web comparison replays supplied calls, which cannot
detect differences in the generated steering or card choices.

**Fix.** Use fresh test output, require the expected summary and records,
and freeze a short bot-run result with steering and at least one accepted
random card. Compare newly generated output across the Windows and Node
builds and replay the records. Keep the existing golden replay checks
as the independent rules check.

### 3.2 The arc's comparison with the real swing misses the boundary cases — **should fix**

**Where.** `tests/flow_arc_tests.cpp:22–45,48–102`,
`src/flow/arc.cpp:38–61`, `src/rules/pick.cpp:249–299`,
`docs/DESIGN.md:39`.

The stats matrix really checks reach, width and the Backswing flag. The
event comparison uses one static world with two Pale Crawlers, distinct
gaps and no Backswing. It never checks exact reach, or a cross-kind tie
where the lower id loses if the arc simply visits crawlers first. Also,
the displayed twin is the opposite of the current primary aim. A
pending backswing's actual angle was fixed by the previous swing and
can differ after the target moves or dies. The wording “where the next
swing will go” overstates what the preview shows in that interval.

**Fix.** Compare real swing events at exact reach and in a cross-kind
tie with the bat's id lower. Decide whether the arc previews a primary
swing and its potential follow-up, or shows the queued backswing itself.
Document and test the chosen meaning, including a target change during
the delay. Keep the comparison through the rules' tests rather than
letting the flow include `systems.h`.

## 4. Trouble later and documentation

### 4.1 The web documents describe fewer skips and stronger recovery than shipped — **could fix**

**Where.** `AGENTS.md:333–340,363–365`, `docs/HANDOFF.md:54`,
`docs/ARCHITECTURE.md:228`, `tools/batch.cpp:26–32`,
`CMakeLists.txt:222–235`.

The handoff and standing orders still say Node skips three tests. It
skips seven today, five replay-process cases, one throw-recovery case,
and one whoosh case. The architecture and batch usage comment promise
the batch goes on after a C++ throw, with only native faults called out
as stopping Node in the usage comment. The Node target is built without
C++ exception catching, as the skipped test acknowledges. The standing
orders also say the borders check skips the tools, although it now
checks `tools/bot`.

**Fix.** Update these descriptions together. Move the old-version and
tally CLI assertions into script-driven checks where practical, so CTest
can exercise the actual Node entry point even though the test executable
cannot spawn it.

### 4.2 Average fall times are rounded before aggregation — **could fix**

**Where.** `tools/bot/batch.cpp:227–239,279–292,308–313`,
`tools/longjob.ps1:199–208,302–307`, `docs/LONGJOB.md:49`.

The long job computes its average from each row's already-truncated
`m:ss`. The batch computes it from ticks and truncates just the average.
The smoke batch already demonstrates the difference. Its rows say 1:42
and 1:41, which the long-job arithmetic would report as a 1:41 average,
while the footer based on ticks says 1:42. The two tools can disagree on
the same runs by one second.

**Fix.** Include exact ticks in the per-run data consumed by the long
job, and round when printing. If whole seconds are enough for this use,
document that the table averages the displayed seconds.

### 4.3 The standing-still aim has no stated pass rate — **could fix**

**Where.** `docs/DESIGN.md:205–211`, `docs/DECISIONS.md:414–424`,
`docs/LONGJOB.md:47`, `docs/HANDOFF.md:53`.

The design says a still bot falls within three minutes. The reported
sample at the final lamp setting had 463 of 500 by three minutes and
averaged 1:56. On the literal reading, 37 seeds miss the aim. On an
average-time reading it passes. The long job explicitly skips this
measure, so its verdict cannot resolve that choice.

**Fix.** Record the owner's intended criterion and the status of the
existing 500-seed result against it. This needs no new balance run or
tuning change.

## Keep these properties

- The normal bot sends the same digital steering and card commands as
  the app's keyboard path. It goes through `Flow::press` and
  `Flow::advance`, including the human card lockout. The recorded calls
  replay without the bot, SDL, or its extra RNG streams. The slightly
  over-rounded nanosecond frame in `tools/bot/batch.h:22–26` gives one
  step throughout an ordinary batch run. This is a useful way to reuse
  the live flow without introducing a second stepping path.
- The lamp change warrants the 0.5.0 version bump and the five updated
  fingerprints. The title-only fingerprint correctly stayed the same.
  The later Long Haft steering change belongs to the player, so it
  changes the calls a new batch generates while existing records
  preserve their results. For default tuning before Long Haft, `32 - 10`
  is exactly the old 22-pixel threshold. The selective rerun described
  in decision 34 follows from that code, and the reported unchanged-seed
  spot check is a sensible independent check of the premise.
- Decision 34 pools damage across runs before taking the bats' share.
  The tally implements that weighting, and deliberately uses the damage
  amounts in the game's events. The long job's paired comparison uses
  seeds on which the two policies disagree. Keep pairing by seed and
  interpreting “same” as below the chosen threshold rather than equal
  win probabilities.
- A frozen tool copy, an exclusive lock and the `.playing` directory
  renamed after completion are the right building blocks for resuming.
  Strengthen the proof that each part belongs to that job and is complete
  before counting it.
