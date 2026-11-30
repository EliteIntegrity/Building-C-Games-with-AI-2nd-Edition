# The Contract Writer's Report, Chapter 22

26 November 2026. A fresh contract writer, from `contract-brief.md`, in `pilot-content` on the branch `content`, with two follow-ups: first comments for the 49 contract files, and `Fight.h`'s. The harness's counters: 84 tool uses, about 39 minutes and 288,602 tokens. Its last message, word for word:

---

It's done, and nothing is committed. `src/rules/Fight.h` now opens with "The front of a fight: its choices, its events, its View and its record." I deleted the one blank line before its closing brace, so it stays at 500 lines; nothing else in it changed.

I rewrote `tests/contracts.sha256` with the full path for `-DROOT`. The length check passes with no file over 500 lines, and the contract check passes on all 134 contract files. All 49 contract files now open with a first comment.


---

Its first report, word for word:

I've written the Chapter 22 contract in `C:\LCPPBBG\WITH AI\pilot-content`, on the branch `content`, with nothing staged or committed. Every preset builds, and in each one the only checks that fail are the two new ones, `docs_check` and `docs`, both waiting for the builder.

**What I wrote**
- **`docs/DOCS.md`**: the rules. Every source file opens with a comment, and the map uses its first sentence. Every part has a `README.md` with four fixed headings (What It Does, What It May Use, Where to Start Reading, Its Files). The exact layout of `docs/MAP.md`, which the check writes when run with `-DWRITE=ON`. What counts as a name the project has. The handover. Size limits for `AGENTS.md` and `HANDOFF.md`. The exact words of each problem the check reports.
- **`tests/DocsCheckTests.cmake`**: 20 cases. Each makes a small tree, runs the check, and says what it must report and how many problems.
  - It covers the brief's list (no first comment; a map line stale, missing or for a gone file; a README missing a heading or a file; a name the project lacks; a tree with every rule kept, which must pass).
  - It adds cases for my own choices: an empty comment, headings out of order or extra, the size limits, an unclosed code span, and the map write and its refusal.
  - It takes `-DCHECK=`, so a candidate check can be tried before it replaces the real one.
- **`tests/DocsCheckTree.cmake`**: a file the brief didn't name. It holds the good tree the cases plant their faults in, because one file would have gone over the 500-line limit.
- **`tests/CheckDocs.cmake`**: the stand-in, which fails every case.
- **Edits**:
  - `tests/CMakeLists.txt` registers the `docs_check` and `docs` tests.
  - `tests/CheckContracts.cmake` now treats `DOCS.md` and the two new test files as contract files, and I rewrote `tests/contracts.sha256`.
  - `AGENTS.md` gets an entry for the docs check.
  - `docs/DECISIONS.md` gets a dated decision.

**Proof**
- A throwaway check in my scratchpad passed all 20 cases and ran on the real tree in about a second.
- I planted 34 mistakes in copies of it, and each was caught by at least one case.
- One mutant got through at first: treating a comment after `#pragma once` as the first comment. I fixed that case, then deleted the throwaway and its copies.

**Test results**
- In all three presets, every CTest check passes except `docs_check` and `docs`, which fail on the stand-in.
- `book_tests.exe` passes.
- `tests.exe` fails 4 cases, all Chapter 21 picture contract tests. They fail at the branch's tip already (it's the Chapter 21 contract commit), and I changed no C++.

**What I chose that the brief didn't say**
- **Source files** are the length check's code files, except `CMakePresets.json`. The comment must be the very first line, so a header puts it above `#pragma once`.
- **The first sentence** runs to the first full stop followed by a space, or is the whole comment if there's none.
- **Parts** are every folder in `src/`, at any depth, that holds a source file of its own, so the screen part's folders each get a README. The folders in `tests/` aren't parts; the map covers their files.
- **Its Files** lists exactly the folder's files (not the README itself), each as a list item starting with its name in code font.
- **The map** is one line per source file, as `- `path`: sentence`, sorted byte by byte under a fixed header. The check compares it line by line, then as a whole.
- **Names in code font:**
  - Fenced blocks, spans with spaces or placeholders, numbers and paths in `out/` aren't checked.
  - A name passes if it's a path or the end of one, a file or folder name, or a word or exact text found in the code and data, comments and strings included but never the documents.
  - Qualified names pass if every piece is a word the code has.
  - `MAP.md` and `docs/reviews/` aren't checked.
  - The number rule exists so the frozen `DATA.md` passes; it had `5.0` and `5e0`.
- **Limits:** `AGENTS.md` at most 200 lines and `HANDOFF.md` at most 100, and both must exist. The brief's concern was the length of `AGENTS.md`, but the numbers are my judgment.
- **Problems are reported in fixed words** (listed in `DOCS.md`), each on a line of its own, with "The docs check found N problem(s)" first.

**Left for the builder**
- The real check.
- The documents. On the real tree today, my throwaway found 208 problems:
  - 187 files with no first comment
  - 11 parts with no README
  - no map and no handover
  - `AGENTS.md` at 670 lines
  - 7 names in code font the project doesn't have. Some are real drift: `rules/EnemyName.h` in `DECISIONS.md` is gone. `timing.txt` in `ARCHITECTURE.md` belongs to a `--shots` mode that doesn't seem to exist. `light_`, `prototype`, `worm-7.txt`, `mother-7.txt` and `heap-use-after-free` aren't in the code either.

**What the contract should settle but couldn't**
- **49 of the 187 files are contract files** (the 25 shared headers and 24 in `tests/contracts`), which no builder may edit. Either you approve first comments for them, which I could add in this contract with the hashes rewritten, or the rules exempt them. I'd add them, but it's your call.
- **Your own files:** the section "Who Owns What, in Part 3" in `AGENTS.md` is still out of date, as you said, and I didn't touch it. You may want the builder to cut it along with the rest of `AGENTS.md`.
- **The handover can't be checked for freshness**, only that it exists and is short enough.

I didn't read the first build's Chapter 22 files in `evidence\ch22`, to keep the pilot independent. My throwaway build script overwrote an older `build.ps1` and `build.log` at the root of the scratchpad.

---

Its report on the first follow-up, word for word:

I've added first comments to 48 of the 49 contract files. The one I didn't do is `src/rules/Fight.h`, which needs your call on one extra change.

**What changed**
- **48 contract files** (24 shared headers and 24 in `tests/contracts`): each now opens with a comment of one or two lines saying what it's for. The diff shows only added lines in them; no other line changed. The comment's first sentence is what the map will show for the file. For example, `src/rules/Hash.h` now opens with: "The hash: the FNV-1a hash of text, which proves that a replay reached the same end, and takes the data's fingerprint."
- **`tests/contracts.sha256`**: I rewrote it with `cmake "-DROOT=C:\LCPPBBG\WITH AI\pilot-content" -DWRITE=ON -P tests\CheckContracts.cmake`. The contract check passes on all 134 contract files.
- **Length check**: passes. Every comment line is within 80 characters, and the longest file that got a comment, `tests/contracts/DataHelpers.cpp`, went from 453 to 455 lines.
- **Nothing else** changed since my first report, and nothing is staged or committed.

**Presets, run again as before**
- All three build, and in each one the only failing CTest tests are `docs_check` and `docs`, which wait on the stand-in check.
- `book_tests.exe` passes.
- `tests.exe` fails the same 4 Chapter 21 picture cases, which, as you say, is only because this branch's tip is the Chapter 21 contract.

**`src/rules/Fight.h` needs a decision**
It has exactly 500 lines, the length check's limit. A first comment makes it 501, so the length check would fail. With nothing else changed in it, it can't get one. Unless something changes, the real docs check will always report it, and the builder can't touch it.

I recommend I also delete Fight.h's blank line between its last declaration (`checkSetup()`) and the namespace's closing brace, then add its comment and rewrite the hashes again. The comment would be:

"The front of a fight: the choices it allows, and its events, View and record, from the first turn to the last."

Shall I do that, yes or no?

The script that added the comments is `<scratchpad>\ch22-first-comments.py`, and it lists every comment.
