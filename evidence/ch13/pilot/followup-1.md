Thanks: a thorough job, and the planted memory bug that only AddressSanitizer caught is a good proof. Your choices stand. Two things more:

1. **The contract is more than its tests.** The contract files are the shared headers, which `docs/ARCHITECTURE.md` lists, and `docs/DATA.md`, as well as the tests in `tests/contracts`. Add them to the list, so a change to any of them stands out the same way.
2. **The architecture's "How It's Tested"** should name the new checks and the one command, briefly.

Run `check.ps1` again, and tell me what you changed. Don't commit.

## A Note on the Counters

Added 20 November 2026 by the lead, from the harness's notices: this follow-up took 24 tool uses, about 5.6 minutes and about 37,000 tokens. A second follow-up came after it, in `followup-2.md`.
