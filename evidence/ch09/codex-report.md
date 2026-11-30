# Review of 40e3d06

Commit: `40e3d061627a90b61f3083adab3cecca2b8d652f`

Cards as data: the data files, the loader and the Drip Bats.

Reviewed the commit against `AGENTS.md`, `docs/DESIGN.md`,
`docs/ARCHITECTURE.md`, `docs/DECISIONS.md`, and the existing data contract
in `docs/DATA.md`. Findings below concern behavior introduced or newly
exposed by loading editable data. No implementation or contract was changed.

## 1. Bugs

### 1.1 Unrepresentable JSON numbers escape the error report — **must fix**

**Location:** `src/content/Load.cpp:59-61`.

`parse()` catches only `nlohmann::json::parse_error`. A numeric token such
as `1e1000` causes the bundled parser to throw
`nlohmann::json::out_of_range` instead. For example, a `cost` of `1e1000`
never reaches `Fields::number()`. Neither application catches this
exception, so a data mistake terminates the program instead of producing
the promised list of problems. Parsing also stops before the remaining
files can be checked.

This follows directly from the overflow branch in the bundled parser at
`third_party/nlohmann/json.hpp:13126-13130`; it was not exercised by
changing data files during this review.

**Suggested fix:** Convert parser numeric-overflow exceptions into a
`Problem`, retaining the file and available position/token information,
and continue checking the other files. Keep the existing syntax-error
diagnostics. Add a loader test containing `1e1000` and an independent
problem in another file; require a returned problem list without an
exception. The current large-number test uses `99999999999`, which fits
the parser's numeric storage and does not cover this path.

### 1.2 Accepted effect amounts can overflow combat arithmetic — **must fix**

**Location:** `src/content/Effects.cpp:101-113`; downstream arithmetic in
`src/rules/Effects.cpp:62-66` and `src/rules/Effects.cpp:135`.

The new loader accepts `2147483647` as a `change_light`, `gain_stamina`,
or `guard` amount. That fits an `int`, but the engine adds it to an
existing `int` before applying any limits. A card with
`{"do":"change_light","amount":2147483647}` and matching text passes
validation; played at the starting Light of 6, it evaluates
`6 + INT_MAX` before `setLight()` clamps the result. That is signed
overflow, not a defined increase to 10. Stamina has the same issue, and
two Guard gains can overflow accumulated Guard.

The arithmetic predates this commit, but editable data now feeds it values
that the loader explicitly accepts. This can corrupt combat and undermine
the requirement that replays behave identically across compilers.

**Suggested fix:** Make arithmetic safe for the accepted input range. For
Light, use a wider intermediate and clamp to 0 through 10 before narrowing.
Audit Stamina and Guard accumulation for defined overflow handling too.
Do not quietly narrow the data contract to make these inputs disappear;
any new contractual limits need the owner's approval. Add tests that load
boundary-valued effects and actually apply them, including repeated Guard
gains. Merely checking whether each JSON value fits an `int` is insufficient.

### 1.3 A PATH launch loads data from the wrong directory — **should fix**

**Location:** `src/runner/main.cpp:79-84`.

`argv[0]` is not necessarily an executable path. When it is just
`runner.exe`, `parent_path()` is empty and the runner reads `data` relative
to its working directory. This contradicts the documented behavior of
loading the folder beside the executable. It either fails to start or,
if the working directory has another data set, silently uses that set for
a replay.

**Reproduced:** Put `out/build/windows-debug` on the process's `PATH`, use
the project's `docs` directory as the working directory, and run
`cmd /d /c runner.exe`. The existing executable reports all three files
missing from `data\...`, despite their presence beside the executable.

**Suggested fix:** Resolve a bare executable name through the executable
search path before deriving the data directory, while keeping the runner
within its allowed dependencies. An explicit data-directory option would
also satisfy the architecture's requirement to try another data folder.
Add an integration check launching the runner by name from a directory
without data, and another with unrelated data, so the latter cannot be
silently selected.

### 1.4 A short valid fight loses its entire event report — **should fix**

**Location:** `src/runner/main.cpp:204-214`.

The runner always attempts three end-turn choices and prints events only
after all three succeed. Now that starting health and enemy damage come
from data, a valid configuration can finish the fight sooner. For example,
`startingHealth: 1` with the shipped Crawler loses on the first end turn.
The second choice is correctly refused by the rules, but the runner treats
that normal ending as an error, returns 1, and prints none of the events,
including the death and loss that explain the result.

**Suggested fix:** Stop advancing when `fight.view().over` is true, then
print the events collected so far and return success. Keep failure handling
for a refused choice in an unfinished fight. Add a runner test with a
valid low-health tuning table that checks the loss events and exit status.

## 2. Broken rules

No separate dependency violation or change to an owner's contract was
found in this commit. The include check passes. No listed shared rules
header or contract test body changes in the diff, and nlohmann/json was
already present. Changed code files remain below 500 lines, with no code
lines over 80 characters found in the changed files.

## 3. Missing checks

### 3.1 Replays never check the loaded content fingerprint — **should fix**

**Location:** `src/game/main.cpp:77-78`,
`src/game/DebugFight.cpp:173-174`, and `src/runner/main.cpp:243-253`.

The loader computes a fingerprint, but the game discards it when creating
`DebugFight`, saved records contain only the engine version, seed and
choices, and the runner checks only the engine version. Changing valid
data therefore leaves an old record apparently compatible. For example,
increase `startingHealth` from 50 to 51 after recording a fight: the same
choices can remain legal, and replay succeeds with a different final
state and hash, without explaining that the data changed.

The architecture explicitly calls for a content fingerprint so a save made
before retuning says so. Computing and testing a fingerprint in isolation
does not provide that check. The final-state `.hash` is not a substitute:
it identifies a different result only after replay, and the runner does
not read it automatically.

**Suggested fix:** Bind saved records to the loaded fingerprint and check
it before applying choices. The full run-record work is scheduled for
Chapter 16, and changing the shared `Record` contract requires the owner's
OK; the fixing instance must not modify that contract unilaterally. An
interim companion metadata file can protect newly saved fights without
changing the existing record syntax, with an explicit policy for older
records lacking metadata. Add an integration test that saves with one data
set and replays with a valid retuned set, expecting a compatibility message.

The regression checks missing for the four concrete bugs are specified
with those findings rather than repeated here.

## 4. Trouble later

No additional maintenance finding warrants a separate fix. In particular,
the duplicated fight options and setup construction in
`src/game/Fights.cpp:6-23` and `src/runner/main.cpp:43-46,90-100` currently
agree and are explicitly anticipated by `AGENTS.md`. Keep them synchronized
until records carry their setup; do not resolve the duplication by making
the runner depend on the game.

## Deliberate choices worth preserving

- The Bats do not gain Might when one dies yet. `docs/DESIGN.md` schedules
  their frenzy and statuses for Chapter 11, whereas this is the Chapter 8
  data work. Its absence is not a defect in this change.
- `src/content/Cards.cpp:95-98` retains ids of invalid entries for reference
  checking, while withholding those entries from the usable catalog. This
  avoids misleading secondary errors about the starting deck. Both callers
  stop when the loader reports problems, so they do not use that partial
  catalog.
- `src/content/Fingerprint.cpp:80-86` fingerprints normalized definitions,
  not raw JSON. Ignoring whitespace, card ordering and explicitly written
  default targets is useful and covered by tests. Names and text belong in
  this fingerprint under the existing `Content` contract.
- `src/game/DebugFight.h:63-66` keeps the catalog alive before the optional
  fight that refers to it. Constructing a fight in place when selected and
  destroying it on return to the menu preserves that lifetime relationship.

## Validation and limits

- The existing Debug `tests.exe` passed all 91 test cases and 20,692
  assertions. Both golden-record files were present before running it.
- Ran `tests/CheckIncludes.cmake` directly with the installed CMake:
  273 includes in 65 files passed.
- The existing runner replayed `tests/records/first_fight.txt` to
  `13209838092158178478`, matching its checked-in `.hash`.
- The existing runner's `bats` demonstration completed its three turns and
  printed both enemies' attacks.
- Reproduced the PATH-launch failure described above. Other boundary
  findings are based on tracing the source and bundled parser, without
  changing data or creating test fixtures.
- No fresh build or CTest invocation was performed: they would write build
  artifacts or logs, contrary to this review's report-only instruction.
  Results from existing executables are not proof of a fresh build of HEAD.
- The working tree was clean before the review. This report is the only
  file created or changed by the review.
