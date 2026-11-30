Some of the rules in `AGENTS.md` are only as good as everyone's memory, so
turn each one that a machine can check into a check that CTest runs:

- no code line over 80 characters, and no file over 500 lines
- every test file in `tests/` built into `tests.exe`
- no `float` or `double` in the rules
- the contract files unchanged since I last committed them, so a change
  to one stands out in the diff as a change to the list it's checked
  against

Then keep a golden record of each of the other fights too, so the replays
cover chance and called enemies, and check that every record in
`tests/records` replays to its hash. Add a preset that builds the tests
with AddressSanitizer and runs them. Last, make one command that builds
every preset and runs every check, and stops at the first failure, so a
failed build can't pass for a good one. Write that command into
`AGENTS.md` as the one to run before you tell me a job is done.
