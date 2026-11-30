Thanks, this is a clear proposal. My answers to your three:

1. Fixed steps of 1/120 second: yes.
2. Creatures react to the lamp's steady reach: yes.
3. A test library: use doctest, as our other game does, so there's one way
   of writing tests across both. It's one header, and you have my OK to
   add it: copy `doctest.h` and its `LICENSE.txt` from
   `C:\LCPPBBG\WITH AI\pilot\third_party\doctest` into
   `third_party/doctest`, as they are.

One question before you write it down. You promise that the same build,
seed, steering and choices give the same run. The browser build is a
different build, made by a different compiler with a different library.
Should a run recorded on Windows replay the same in the browser? I'd like
it to, as Wickdown's runs do, so that one record is a bug report on either.
What would that take with fractions in the rules, and is it worth it?
Recommend one: the same everywhere, with whatever rules that needs, or the
same within one build only.

Then write it down, with no code yet:
- the architecture, as `docs/ARCHITECTURE.md`;
- a new `docs/DECISIONS.md`, one entry for each decision, saying what was
  decided and why, these four among them;
- the parts table, the rule that only `app` and `look` may use SDL, and
  how to build and test, in `AGENTS.md`.

Don't commit. Tell me what you wrote, and anything you changed from the
proposal.
