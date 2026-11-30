# Wickstand's Architecture, the Second Round, Chapter 4

19 November 2026. The same instance that wrote the proposal in `report.md`, after the follow-up in `followup-1.md`, word for word, with leave to read Wickdown's copy of doctest to copy it. The harness's counters for this round: 16 tool uses, and about 13 minutes. Its session came to 377,449 tokens in all. What it said, word for word:

---

I wrote the architecture down and copied doctest in. Nothing is committed, and no code was written.

## Your question: the same run on every build?

I recommend the same run everywhere, and that's what I wrote down as decision 5.

Plain `+ - * /` and `sqrt` already give the same bits on Windows and in the browser, because IEEE 754 fixes how they round. Runs drift apart for three other reasons, each with a fix:

- **Library math.** `sin`, `cos`, `atan2`, `exp` and `pow` are only nearly exact, and Microsoft's library and Emscripten's can differ in the last bit. With 300 creatures pushing each other, one bit can become a different run within seconds.
  - Fix: base gets its own sine, cosine, arctangent and exponential, about 100 lines built from plain arithmetic.
  - The rules may use only the exact functions in `<cmath>`: `sqrt`, `fabs`, `floor`, `ceil`, `round` and `fmod`.
- **The compilers.** Either may fuse a multiply and an add into one step, which rounds once instead of twice.
  - Fix: Visual C++ keeps `/fp:precise`, and never gets `/fp:fast` or `/fp:contract`.
  - The browser build gets `-ffp-contract=off`, and never `-ffast-math`.
- **C++ itself.** It leaves the order of `a() * b()` to the compiler. The prototype has lines like `rng.direction() * rng.range(260.0f, 760.0f)`, where the two draws can happen in either order.
  - Fix: no two random draws in one statement.

The usual habits come with these:

- no unordered containers and no random distributions from `std`;
- any sort breaks ties by id;
- whole numbers have fixed sizes where size matters, since `size_t` is 64 bits on Windows and 32 in the browser;
- steering reaches the rules as whole numbers from −100 to 100, so a record holds exactly what the rules were given.

**Is it worth it?** Yes. Doing it now costs about 100 lines of math and some care. Doing it later means hunting every `std::sin` and double draw through 2,500 lines once the browser build disagrees. The stored records it needs also earn their keep on a single build: they prove that a job which shouldn't change play didn't. Only the rules need these habits; the look, the sound and the tools can use `<cmath>` freely.

**How it's checked:**
- The border check rejects inexact `<cmath>` calls and double draws in `src/rules`.
- The tests replay stored records and compare them with stored fingerprints.
- The browser build will replay the same records. Until it exists, sameness across builds can't be proven, only guarded by the habits.

## What I wrote

- `C:\LCPPBBG\WITH AI\wickstand\docs\ARCHITECTURE.md` (new).
- `C:\LCPPBBG\WITH AI\wickstand\docs\DECISIONS.md` (new): 11 entries, with a date, "Decided" and "Why" for each. Your four are entries 4, 5, 7 and 11. A "Still Open" section lists two items: how a player finds a run's record to send, and where the browser keeps the save.
- `C:\LCPPBBG\WITH AI\wickstand\AGENTS.md`: the parts table, the rule that only `app` and `look` may use SDL, and a new Testing section on how to build and test.
- `C:\LCPPBBG\WITH AI\wickstand\third_party\doctest\doctest.h` and `LICENSE.txt`: doctest 2.5.3, byte-identical to the pilot's.

## Changed from the proposal

- **Tests:** doctest replaces my own check header.
- **The same run everywhere** adds:
  - base's own math, which raises base from 200 to 300 lines;
  - steering given to the rules as whole numbers;
  - a record of every call made on a run, and fingerprints, which raise the rules from 2,400 to 2,500 lines;
  - three new kinds of check: stored records, base's math, and the habits in the border check;
  - a fifth tool, `replay`, and the shots tool can now show a moment from a record;
  - the compiler settings.
- **A rename:** the data kept between sessions is now "the save", because "record" now means a run's record.
- **The prototype's lessons** moved into decision 1. The architecture has a "From the Prototype" table instead, showing which old file feeds which part.
- **Each part's front headers** are now named in a table. The rules' front is five headers, not the "one or two" I wrote before.

## Beyond what you asked

- **In `AGENTS.md`**, drop any you don't want:
  - a line saying to read the architecture before any job on the code;
  - a pointer to the rules' habits;
  - how to make an optimized build for the balance runs;
  - a note that the tests arrive with the skeleton and the tools with the third step.
- **"Our other game":** I took this to be Wickdown, and wrote it that way in decision 11 and in the testing section.

## How to check

- `git status` shows `AGENTS.md` modified, and `docs/ARCHITECTURE.md`, `docs/DECISIONS.md` and `third_party/doctest/` new.
- `git diff AGENTS.md` shows the change: 56 lines added, 2 changed.

Two notes:
- **A correction:** earlier I said the pilot's doctest files have Windows line endings. A faulty count misled me; they use Unix line endings, like everything here.
- **The old bot:** the bot that measured the prototype exists only in `C:\LCPPBBG\WITH AI\wickstand\build\design-check`, which git ignores. It's worth copying somewhere safe before that folder is cleaned, since the bot job will port it.
