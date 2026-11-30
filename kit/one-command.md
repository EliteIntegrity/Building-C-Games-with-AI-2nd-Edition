# The One Command

For turning the standing orders' checkable rules into checks, and ending
every job with one command. Made from Wickdown's and Wickstand's briefs,
their `check.ps1` and `check.cmd`, and their reviews, in Chapter 13 of
*Building C++ Games with AI*, with their game details turned into blanks.

---

For the brief:

> Some of the rules in `AGENTS.md` are only as good as everyone's memory,
> so turn each one that a machine can check into a check that CTest runs:
> [each rule, a line each]. Each check names the file and the line, and
> fails when it finds nothing to check. Prove each one on planted faults,
> and on near misses that should pass. Add a preset that builds the tests
> with AddressSanitizer and runs them. Last, make one command that builds
> every preset and runs every check, and stops at the first failure, so a
> failed build can't pass for a good one. Write that command into
> `AGENTS.md` as the one to run before you tell me a job is done.

The command, in [the game's folder], as [its name]:

1. Start [the build tools], unless they're started already. If they can't
   be found, say so and exit with 1.
2. For each preset, [the quickest first], configure it, build it and run
   every check, counting a run that finds no tests as a failure.
3. At the first step that fails, say which preset failed, run nothing
   after it, and exit with 1.
4. Only when every step of every preset has passed, say so and exit
   with 0.

---

- Keep each check's planted faults, and a run on an empty folder, as
  tests of their own, so that each check proves itself on every run.
- Run each check by hand too, from the game's folder, with the folder
  named from there. A check that passes on nothing is telling a lie.
- Make the one command fail on purpose, and read the exit code it ends
  with, not just what it prints.
- A check that lets a file off by name is a rule with an exception. Send
  it back, or write the reason in the decisions file.
- A change to a check, or to the list it holds files to, is a change to a
  test, and only you decide it.
