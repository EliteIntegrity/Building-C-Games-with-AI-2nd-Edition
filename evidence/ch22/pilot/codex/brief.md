Codex has reviewed Part 3, and its report is `docs/reviews/part3.md`.
Read `AGENTS.md` first, as always, and then the report. Then:

- Fix everything it marks **must fix**.
- Fix what it marks **should fix**, unless you disagree. If you do, say
  why instead.
- Leave what it marks **could fix**, and list those for me.
- Don't change anything the report doesn't mention.

Finding 2 needs my decision as the owner, and here it is. A rule change
that can change a replay changes the version, so the record's version
goes up, and a run saved by an earlier version is set aside with a clear
message, never replayed under rules it wasn't made with. Carry On then
offers a new run, and the old save stays beside it, renamed. Remake the
golden records under the new version, and keep one made before the change
as a test that it's set aside, not replayed. A contract file changes only
with my OK: you have it for the record's version and the tests that pin
it, with the hash list rewritten.

Before each fix, write a test that fails without it. Run `.\check.ps1`
before you finish. Tell me what you fixed, what you didn't and why, and
anything in the report you think is wrong.
